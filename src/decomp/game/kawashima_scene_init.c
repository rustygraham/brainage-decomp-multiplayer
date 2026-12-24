#include "game/save_system.h"
#include "game/scene_ids.h"
#include "sdk/nitro.h"
#include "sdk/nnsys.h"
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
    u16 f0;
    u8 f2;
    u8 f3;
    u8 pad4[3];
    u8 f7;
} SaveProf;

typedef struct {
    u8 pad0[8];
    u16 f8;
    u8 pada[0x17 - 0xa];
    u8 f17;
} SaveData1;

typedef struct {
    u8 pad0[0x14];
    u16 f14;
} SaveData2;

typedef struct {
    s32 f0;
    s32 f4;
} Sub378;

typedef struct {
    u8 pad0[0x10];
    s32 f10;
} Sub428;

typedef struct {
    u8 pad0[0x7e4];
    s32 f7e4;
    s32 f7e8;
} Scene39C10;

typedef struct {
    s32 a[23];
} Arr23;

typedef struct {
    u8 pad0[0x290];
    u8 f290[0x6a0 - 0x290];
    s32 f6a0;
    s32 f6a4;
    u8 pad6a8[0x6b0 - 0x6a8];
    s32 f6b0;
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
    u8 pad6e0[4];
    void *f6e4;
    void *f6e8;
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

extern void *Kawashima3D_Create(void *h, s32 mode);
extern void Kawashima3D_ResetState(void *h);
extern void Kawashima3D_SetAnimGroup(void *c, s32 grp);
extern void *MicRec_Create(void *s, s32 disabled);
extern void MicRec_SetMode(void *s, s32 mode);
extern void *DocDialog_Create(void *s, s32 a1, s32 a2, s32 a3, s32 a4, s32 a5, s32 a6, s32 a7, s32 a8);
extern void DocDialog_Init(void *s);
extern int Locale_GetLanguage(int arg);
extern void FileLoader_ReadSlice(const char *input, int offset, void *destination, u32 count);
extern void *TextMgr_Create(void *m, s32 a1, s32 a2, s32 a3, void *b1, void *b2, s32 b3, s32 c1, s32 c2, const char *path);
extern void TextMgr_LoadPalette(s32 is_main, s32 pal_idx, s32 has_red, s32 mode, s32 is_bg);
extern void TextMgr_ClearWindow(void *m, s32 is_main, s32 is_bg);
extern const void *TextMgr_DrawMessageById(void *m, s32 is_main, s32 msg_id, s32 x, s32 y, s32 a5, s32 a6, s32 flags, s32 a8, s32 a9);
extern void KawashimaScene_GetGameBannerInfo(int id, int *outA, int *outB);
extern s32 SaveSystem_HasPlayedGameToday(s32 slot, s32 idx);
extern s32 Text_GetTrainingRankMsgId(s32 id, s32 score, s32 param);
extern s32 Text_GetTrainingUnitMsgId(s32 id);
extern int KawashimaScene_PickDailyTipMsgId(void);
extern int Math_WrapInt(int value, int low, int high);
extern s32 SaveSystem_IsFeatureUnlocked(s32 slot, s32 bit);
extern char *Text_GetSceneTitle(s32 scene);
extern void DocDialog_SetStringArg(void *s, s32 idx, const char *str);
extern void DocDialog_LoadPlayerNameTag(void *s, s32 slot);
extern Scene39C10 *ResultGraph_Create(Scene39C10 *s);
extern void ResultGraph_InitScene(Scene39C10 *s);
extern void SpeedRankAnim_LoadAndInit(void *a0, void *a1, s32 a2, s32 a3);
extern char *Text_PopUnlockMessage(void *unused, s32 *flags, s32 *out_msg, s32 *out_days);
extern void DocDialog_SetIntArg(void *s, s32 idx, s32 val, s32 pad);
extern void WhComm_SetSendPacket(void *p, s32 a, s32 b);
extern u32 SaveSystem_AddDaysToDate(int year, int month, int day, int delta);
extern s32 Text_GetTimeOfDayMsgId(SaveTime *time);
extern int SaveSystem_CheckDailyEvent(int slot);
extern void DocDialog_SetKawashimaLight(void *s, s32 v);
extern s32 KawashimaScene_GetGuideMsgId(s32 id);
extern void KawashimaScene_GetGuideGfxPaths(int id, const char **outA, const char **outB);
extern void KawashimaScene_PatchGuideEraseTiles(void *self);
extern void Gfx_SetSubBg3Offset(int x, int y);
extern void TextMgr_SetStringTag(void *m, s32 idx, const char *str);
extern s32 TextMgr_CountLines(void *m, const void *str);
extern int BrainAgeCheck_GetAverageScore(void);
extern int BrainAgeCheck_ScoreCalc20(int frames);
extern int BrainAgeCheck_ScoreWordMemory(int score);
extern int BrainAgeCheck_ScoreStroop(int frames);
extern int BrainAgeCheck_ScoreSpeedCount(int frames);
extern int BrainAgeCheck_ScoreConnectMaze(int frames);
extern int BrainAgeCheck_ScoreNumberCrunch(int frames);
extern s32 SaveSystem_RecordGameScore(s32 slot, s32 game, u16 score, s32 mark_played, s32 extra);
extern int SaveSystem_CountPlayedDaysForGame(int idx);
extern void KawashimaScene_LoadBrainAgeDigits(void *self, s32 a1, s32 a2);
extern void MenuPatch_PatchDownloadToMultiplayer(void);
extern void MenuPatch_PatchHeaderBeltText(const char *label);
extern void MenuPatch_PatchWirelessCalcFooterOnline(void);
extern void MenuPatch_DrawWirelessMenu(int pressedIdx, int forceRedraw);
extern void WebLobby_Init(void *docDialogPtr);

extern s32 g_KawashimaHostSpecialFlag;
extern Sub428 *g_WhCommCtx;
extern SaveProf **g_ProfileHeaderSaves[];
extern SaveData1 **g_TodayRecordSaves[];
extern SaveData2 **g_ProfileMetaSaves[];
extern s32 g_LastResultRankValue;
extern s32 g_IsFirstTimePlayingGame;
extern s32 g_PrevBestGameScore;
extern s32 g_CheckSessionSubFlag;
extern u16 g_PrevUnlockFlags;
extern s32 g_CheckSessionStateFlag;
extern Sub378 *g_SudokuPuzzleList;
extern const Arr23 data_020c6d8c;

extern const char data_020ce014[], data_020ce030[], data_020ce04c[], data_020ce068[], data_020ce094[], data_020ce0b0[];
extern const char data_020ce0d8[], data_020ce104[], data_020ce148[], data_020ce120[], data_020ce170[], data_020ce198[];
extern const char data_020ce1b8[], data_020ce1d8[], data_020ce214[], data_020ce1f4[], data_020ce250[], data_020ce234[];
extern const char data_020ce26c[], data_020ce29c[], data_020ce2cc[], data_020ce2ec[], data_020ce31c[], data_020ce364[];
extern const char data_020ce338[], data_020ce3ac[], data_020ce390[], data_020ce3c8[], data_020ce3f8[], data_020ce418[];
extern const char data_020ce448[], data_020ce490[], data_020ce464[], data_020ce4d8[], data_020ce4bc[], data_020ce4f4[];
extern const char data_020ce51c[], data_020ce53c[], data_020ce56c[], data_020ce58c[], data_020ce5bc[], data_020ce604[];
extern const char data_020ce5d8[], data_020ce64c[], data_020ce630[], data_020ce684[], data_020ce668[], data_020ce6a0[];
extern const char data_020ce6cc[], data_020ce6ec[], data_020ce708[], data_020ce734[], data_020ce75c[], data_020ce77c[];
extern const char data_020ce7b4[], data_020ce798[], data_020ce7d0[], data_020ce7ec[], data_020ce808[], data_020ce824[];
extern const char data_020ce840[], data_020ce85c[], data_020ce87c[], data_020ce8b4[], data_020ce898[], data_020ce8d0[];
extern const char data_020ce8f4[], data_020ce91c[], data_020ce93c[], data_020ce960[], data_020ce988[], data_020ce9a4[];
extern const char data_020ce9c8[], data_020ce9e4[], data_020cea04[], data_020cea44[], data_020cea20[], data_020cea88[];
extern const char data_020cea68[], data_020ceac8[], data_020ceaa8[], data_020ceb04[], data_020ceae8[], data_020ceb20[];
extern const char data_020ceb40[], data_020ceb78[], data_020ceb5c[], data_020ceb94[], data_020cebb4[], data_020cebd0[];
extern const char data_020cebf0[], data_020cec10[], data_020cec4c[], data_020cec30[], data_020cec68[], data_020cec8c[];
extern const char data_020cecc8[], data_020ceca8[], data_020cece8[], data_020ced08[], data_020ced2c[], data_020ced68[];
extern const char data_020ced4c[], data_020ced84[], data_020ceda4[], data_020ceddc[], data_020cedc0[], data_020cedf8[];
extern const char data_020cee18[], data_020cee50[], data_020cee34[], data_020cee6c[], data_020cee8c[], data_020ceec4[];
extern const char data_020ceea8[], data_020ceee0[], data_020cef00[], data_020cef24[], data_020cef4c[], data_020cef74[];
extern const char data_020cef9c[], data_020cefbc[], data_020cefc0[], data_020cefdc[], data_020ceffc[], data_020cf01c[];
extern const char data_020cf054[], data_020cf038[], data_020cf08c[], data_020cf070[], data_020cf0a8[], data_020cf0c8[];
extern const char data_020cf0ec[], data_020cf10c[], data_020cf12c[], data_020cf14c[], data_020cf188[], data_020cf16c[];
extern const char data_020cf1c0[], data_020cf1a4[], data_020cf1dc[], data_020cf208[], data_020cf234[], data_020cf25c[];
extern const char data_020cf284[], data_020cf2a4[], data_020cf2c0[], data_020cf2e0[], data_020cf2fc[], data_020cf31c[];
extern const char data_020cf358[], data_020cf33c[], data_020cf390[], data_020cf374[], data_020cf3ac[], data_020cf3c8[];
extern const char data_020cf3e4[], data_020cf400[], data_020cf41c[], data_020cf438[], data_020cf458[], data_020cf490[];
extern const char data_020cf474[], data_020cf4ac[], data_020cf4d4[], data_020cf4fc[], data_020cf51c[], data_020cf53c[];
extern const char data_020cf560[], data_020cf57c[], data_020cf5b8[], data_020cf598[], data_020cf5f4[], data_020cf5d8[];
extern const char data_020cf62c[], data_020cf610[];

void KawashimaScene_InitScene(GameScene5AFEC *self, s32 mode) {
    self->fea0 = mode;
    Fade_SetBlank(0);
    TouchBtnMgr_Reset(self->f290);

    self->f6cc = 0;
    self->f708 = -1;
    self->f70c = -1;
    self->f710 = 0;
    self->f6b4 = 0;
    self->f6b8 = 0;
    self->f6bc = 0;
    self->f6c0 = 0;
    self->f6c4 = -1;
    self->f6b0 = 0;
    self->f6f0 = self->f6f4 = self->f718 = 0;
    self->f714 = 0;
    self->f704 = -1;
    self->f6fc = self->f71c = 0;
    self->f720 = 0;
    self->f700 = 0;
    self->f77c = self->f780 = 0;

    switch (self->fea0) {
    case 3: {
        void *p;
        g_KawashimaHostSpecialFlag = 0;
        g_AppMode = APP_MODE_TITLE;
        g_PlayMode = PLAY_MODE_NONE;
        Gfx_ResetDisplayMode(3);

        p = AppHeap_AllocObj(0x170);
        if (p) {
            p = Kawashima3D_Create(p, 1);
        }
        self->f6e4 = p;
        Kawashima3D_ResetState(self->f6e4);
        Kawashima3D_SetAnimGroup(self->f6e4, 0);

        p = AppHeap_AllocObj(0x44);
        if (p) {
            p = MicRec_Create(p, 0);
        }
        self->fe98 = p;
        MicRec_SetMode(self->fe98, 2);

        REG_DISPCNT_SUB &= ~0x00300010;
        REG_BG1CNT = (REG_BG1CNT & 0x43) | 0x104;

        FileLoader_LoadWithCallback(data_020ce014, (void *)GX_LoadBG1Char, 0, 0, 0);
        FileLoader_LoadWithCallback(data_020ce030, (void *)GX_LoadBGPltt, 0, 0, 0);
        FileLoader_LoadWithCallback(data_020ce04c, (void *)Gfx_LoadMainBg1Scr, 0, 0, 0);
        FileLoader_LoadWithCallback(Locale_FormatAssetPath(data_020ce068, -1), (void *)GXS_LoadBG0Char, 0, 0, 0);
        FileLoader_LoadWithCallback(data_020ce094, (void *)GXS_LoadBGPltt, 0, 0, 0);
        FileLoader_LoadWithCallback(data_020ce0b0, (void *)Gfx_LoadSubBg0Scr, 0, 0, 0);
        FileLoader_LoadWithCallback(Locale_FormatAssetPath(data_020ce0d8, -1), (void *)GXS_LoadOBJ, 0, 0, 0);
        FileLoader_LoadWithCallback(data_020ce104, (void *)GXS_LoadOBJPltt, 0, 0, 0);
        MenuPatch_PatchDownloadToMultiplayer();

        HW_DB_BG_PLTT_VU16[0] = 0x7fff;
        SpriteGroup_Init(self);
        SpriteGroup_LoadSlot(self, 1, 0, data_020ce120, data_020ce148);

        TouchBtnMgr_AddButton(self->f290, self->f6cc++, 0, 0x75, 8, 0x38, 0xb8);
        TouchBtnMgr_AddButton(self->f290, self->f6cc++, 0, 0xb4, 8, 0x28, 0xb8);
        TouchBtnMgr_AddButton(self->f290, self->f6cc++, 0, 7, 8, 0x28, 0xb8);
        TouchBtnMgr_AddButton(self->f290, self->f6cc++, 0, 0x38, 8, 0x38, 0xb8);

        self->f708 = -1;
        self->f70c = -1;

        REG_DISPCNT = (REG_DISPCNT & ~0x1f00) | 0x300;
        REG_DISPCNT_SUB = (REG_DISPCNT_SUB & ~0x1f00) | 0x1100;
        g_ActiveSaveSlot = 4;
        break;
    }
    case 4: {
        void *p = AppHeap_AllocObj(0x860);
        if (p) {
            p = DocDialog_Create(p, g_AppMode, 0xd1, 0, 5, 1, 0, 1, 0);
        }
        self->f6e8 = p;
        DocDialog_Init(self->f6e8);

        REG_DISPCNT_SUB &= ~0x00300010;
        MenuBg_LoadHeaderBelt((void *)Gfx_LoadSubBg0Scr, 0, (void *)GXS_LoadBG0Char, 0, 0,
                      Locale_GetLanguage(-1) <= 1 ? 2 : 0, (void *)GXS_LoadBGPltt, 1, 0);

        FileLoader_LoadWithCallback(Locale_FormatAssetPath(data_020ce170, -1), (void *)GXS_LoadOBJ, 0, 0, 0);
        FileLoader_LoadWithCallback(Locale_FormatAssetPath(data_020ce198, -1), (void *)GXS_LoadOBJ, 0, 0x6000, 0);
        FileLoader_LoadWithCallback(data_020ce1b8, (void *)GXS_LoadOBJPltt, 0, 0, 0);
        FileLoader_LoadWithCallback(data_020ce1d8, (void *)GXS_LoadOBJPltt, 0x120, 0x120, 0xe0);

        SpriteGroup_Init(self);
        SpriteGroup_LoadSlot(self, 1, 0, data_020ce1f4, data_020ce214);
        SpriteGroup_LoadSlot(self, 1, 1, data_020ce234, data_020ce250);
        SpriteGroup_SetSlotCharOffset(self, 1, 1, 0x300);

        TouchBtnMgr_AddButton(self->f290, self->f6cc++, 0, 0x9c, 8, 0x40, 0xb0);
        TouchBtnMgr_AddButton(self->f290, self->f6cc++, 0, 0x52, 8, 0x40, 0xb0);
        TouchBtnMgr_AddButton(self->f290, self->f6cc++, 0, 8, 8, 0x40, 0xb0);
        if (Locale_GetLanguage(-1) <= 1) {
            self->f70c = self->f6cc;
            TouchBtnMgr_AddButton(self->f290, self->f6cc++, 0, 0xe0, 0x80, 0x20, 0x40);
        }
        self->f708 = self->f6cc;
        {
            s32 *p = &self->f6cc;
            TouchBtnMgr_AddButton(self->f290, (*p)++, 0, 0xe0, 8, 0x20, 0x40);
        }

        REG_DISPCNT_SUB = (REG_DISPCNT_SUB & ~0x1f00) | 0x1100;
        break;
    }
    case 8: {
        void *p = AppHeap_AllocObj(0x860);
        if (p) {
            p = DocDialog_Create(p, g_AppMode, 0xcf, 0, 6, 1, 0, 1, 0);
        }
        self->f6e8 = p;
        DocDialog_Init(self->f6e8);
        MenuPatch_PatchHeaderBeltText("Calc. Battle");

        REG_DISPCNT_SUB &= ~0x00300010;
        MenuBg_LoadHeaderBelt((void *)Gfx_LoadSubBg0Scr, 0, (void *)GXS_LoadBG0Char, 0, 0, 2, (void *)GXS_LoadBGPltt, 2, 0);

        g_KawashimaHostSpecialFlag = 0;
        FileLoader_LoadWithCallback(data_020ce3c8, (void *)GXS_LoadOBJ, 0, 0, 0);
        FileLoader_LoadWithCallback(Locale_FormatAssetPath(data_020ce3f8, -1), (void *)GXS_LoadOBJ, 0, 0x7000, 0);
        FileLoader_LoadWithCallback(data_020ce418, (void *)GXS_LoadOBJPltt, 0, 0, 0);
        FileLoader_LoadWithCallback(data_020ce448, (void *)GXS_LoadOBJPltt, 0x120, 0x120, 0xe0);
        SpriteGroup_Init(self);
        SpriteGroup_LoadSlot(self, 1, 0, data_020ce464, data_020ce490);
        SpriteGroup_LoadSlot(self, 1, 1, data_020ce4bc, data_020ce4d8);
        SpriteGroup_SetSlotCharOffset(self, 1, 1, 0x380);

        /* V2-M4.6: Clean 2-line Calculation Battle heading + 3 uniform 176x44 mode buttons on Sub BG3 */
        TouchBtnMgr_AddButton(self->f290, self->f6cc++, 1, 0x88, 0x60, 0x16, 0x5A);
        TouchBtnMgr_AddButton(self->f290, self->f6cc++, 1, 0x54, 0x60, 0x16, 0x5A);
        TouchBtnMgr_AddButton(self->f290, self->f6cc++, 1, 0x20, 0x60, 0x16, 0x5A);

        self->f70c = self->f6cc;
        TouchBtnMgr_AddButton(self->f290, self->f6cc++, 0, 0xe0, 0x80, 0x20, 0x40);
        self->f708 = self->f6cc;
        {
            s32 *p = &self->f6cc;
            TouchBtnMgr_AddButton(self->f290, (*p)++, 0, 0xe0, 8, 0x20, 0x40);
        }

        MenuPatch_DrawWirelessMenu(-1, 1);
        REG_DISPCNT_SUB = (REG_DISPCNT_SUB & ~0x1f00) | 0x1900;
        break;
    }
    case 9: {
        void *p = AppHeap_AllocObj(0x860);
        if (p) {
            p = DocDialog_Create(p, g_AppMode, 0xd7, 3, 4, 1, 0, 1, 0);
        }
        self->f6e8 = p;
        DocDialog_Init(self->f6e8);
        MenuPatch_PatchHeaderBeltText("Calc. Battle");

        REG_DISPCNT_SUB &= ~0x00300010;
        MenuBg_LoadHeaderBelt((void *)Gfx_LoadSubBg0Scr, 0, (void *)GXS_LoadBG0Char, 0, 0, 0, (void *)GXS_LoadBGPltt, g_AppMode, 0);
        SpriteGroup_Init(self);
        self->f708 = -1;
        self->f70c = -1;
        WebLobby_Init(self->f6e8);
        break;
    }
    case 11:
    case 12: {
        void *p;
        switch (self->fea0) {
        case 9:
            p = AppHeap_AllocObj(0x860);
            if (p) {
                p = DocDialog_Create(p, g_AppMode, 0xd7, 3, 4, 1, 0, 1, 0);
            }
            self->f6e8 = p;
            DocDialog_Init(self->f6e8);
            MenuBg_LoadHeaderBelt((void *)Gfx_LoadSubBg0Scr, 0, (void *)GXS_LoadBG0Char, 0, 0, 2, (void *)GXS_LoadBGPltt, g_AppMode, 0);
            self->f78c = AppHeap_Alloc(0x2800, 0);
            FileLoader_ReadSlice(data_020ce4f4, 0x5000, self->f78c, 0x2800);
            break;
        case 12:
            p = AppHeap_AllocObj(0x860);
            if (p) {
                p = DocDialog_Create(p, g_AppMode, 0xd3, 3, 3, 1, 0, 1, 0);
            }
            self->f6e8 = p;
            DocDialog_Init(self->f6e8);
            MenuBg_LoadHeaderBelt((void *)Gfx_LoadSubBg0Scr, 0, (void *)GXS_LoadBG0Char, 0, 0, 2, (void *)GXS_LoadBGPltt, g_AppMode, 0);
            break;
        case 11:
            p = AppHeap_AllocObj(0x860);
            if (p) {
                p = DocDialog_Create(p, g_AppMode, 0xd9, 3, 4, 1, 0, 1, 0);
            }
            self->f6e8 = p;
            DocDialog_Init(self->f6e8);
            MenuBg_LoadHeaderBelt((void *)Gfx_LoadSubBg0Scr, 0, (void *)GXS_LoadBG0Char, 0, 0, 0, (void *)GXS_LoadBGPltt, g_AppMode, 0);
            break;
        }

        REG_DISPCNT_SUB &= ~0x00300010;
        if (self->fea0 == 9 || self->fea0 == 12) {
            void *tm = AppHeap_AllocObj(0xf8);
            if (tm != 0) {
                void *v0 = G2S_GetBG1CharPtr();
                void *v1 = G2S_GetBG1ScrPtr();
                tm = TextMgr_Create(tm, 0, 0, 0, v0, v1, 0, 2, 1, data_020ce51c);
            }
            self->f6ec = tm;
            TextMgr_LoadPalette(0, 0, 1, 8, 1);
            TextMgr_ClearWindow(self->f6ec, 0, 1);
            TextMgr_DrawMessageById(self->f6ec, 0, 3, 0x75, 0x1f, 0, 1, 7, 0x60, 0x80);
        }

        FileLoader_LoadWithCallback(data_020ce53c, (void *)GXS_LoadOBJ, 0, 0, 0);
        FileLoader_LoadWithCallback(Locale_FormatAssetPath(data_020ce56c, -1), (void *)GXS_LoadOBJ, 0, 0x7000, 0x1000);
        FileLoader_LoadWithCallback(data_020ce58c, (void *)GXS_LoadOBJPltt, 0, 0, 0);
        FileLoader_LoadWithCallback(data_020ce5bc, (void *)GXS_LoadOBJPltt, 0x120, 0x120, 0xe0);

        SpriteGroup_Init(self);
        SpriteGroup_LoadSlot(self, 1, 0, data_020ce5d8, data_020ce604);
        SpriteGroup_LoadSlot(self, 1, 1, data_020ce630, data_020ce64c);
        SpriteGroup_SetSlotCharOffset(self, 1, 1, 0x380);

        self->f70c = self->f6cc;
        TouchBtnMgr_AddButton(self->f290, self->f6cc++, 0, 0xe0, 0x80, 0x20, 0x40);
        self->f708 = self->f6cc;
        {
            s32 *p = &self->f6cc;
            TouchBtnMgr_AddButton(self->f290, (*p)++, 0, 0xe0, 8, 0x20, 0x40);
        }

        REG_BG0CNT_SUB = (REG_BG0CNT_SUB & ~3) | 1;
        REG_BG1CNT_SUB &= ~3;

        switch (self->fea0) {
        case 9:
            REG_DISPCNT_SUB = (REG_DISPCNT_SUB & ~0x1f00) | 0x1300;
            break;
        case 12:
            REG_DISPCNT_SUB = (REG_DISPCNT_SUB & ~0x1f00) | 0x1300;
            break;
        case 11:
            g_WhCommCtx->f10 = 8;
            REG_DISPCNT_SUB = (REG_DISPCNT_SUB & ~0x1f00) | 0x1100;
            break;
        }
        break;
    }
    case 0x4f:
    case 0x51:
    case 0x52:
    case 0x53:
    case 0x54:
    case 0x55:
    case 0x56: {
        s32 slot_18 = -1;
        s32 a_20;
        s32 b_24;
        void *p;

        switch (self->fea0) {
        case 0x51:
        case 0x52:
        case 0x53:
        case 0x54:
        case 0x55:
        case 0x56:
            g_LastGameSceneId = SCENE_CALC_100;
            Audio_PlaySeq(5);
            break;
        }

        KawashimaScene_GetGameBannerInfo(g_LastGameSceneId, &a_20, &b_24);
        self->f770 = 0;
        self->f778 = 0;

        if (self->fea0 == 0x4f) {
            if (g_LastGameSceneId == SCENE_READING_ALOUD) {
                s32 i;
                for (i = 0; i < 4; i++) {
                    if (i != g_ActiveSaveSlot && (*g_ProfileHeaderSaves[i])->f7 == 1 && SaveSystem_HasPlayedGameToday(i, 4) != 0) {
                        s32 diff = (*g_TodayRecordSaves[i])->f8 - 1;
                        if (diff < g_LastResultRankValue) {
                            self->f72c[self->f770++] = 0xe5;
                        } else if (diff == g_LastResultRankValue) {
                            self->f72c[self->f770++] = 0xe7;
                        } else {
                            self->f72c[self->f770++] = 0xe6;
                        }
                        slot_18 = i;
                        break;
                    }
                }
            }
            if (g_IsFirstTimePlayingGame != 0) {
                if (g_LastGameSceneId == SCENE_CALC_20 && g_LastResultRankValue <= 0x708) {
                    self->f72c[self->f770++] = 0x6a;
                } else {
                    self->f72c[self->f770++] = 0x84;
                }
            } else {
                self->f72c[self->f770++] = Text_GetTrainingRankMsgId(g_LastGameSceneId, g_LastResultRankValue - g_PrevBestGameScore, g_LastResultRankValue);
            }
            self->f72c[self->f770++] = Text_GetTrainingUnitMsgId(g_LastGameSceneId);

            if ((*g_TodayRecordSaves[g_ActiveSaveSlot])->f17 == 0) {
                self->f72c[self->f770++] = 0x85;
                self->f72c[self->f770++] = KawashimaScene_PickDailyTipMsgId();
                if (g_CheckSessionSubFlag == 0) {
                    self->f72c[self->f770++] = 0x9d;
                }
            } else {
                Arr23 arr = data_020c6d8c;
                s32 ok;
                s32 picked;
                do {
                    ok = 1;
                    picked = arr.a[Math_WrapInt(Rng_Next(23), 0, 22)];
                    if (picked == 0xbb && SaveSystem_IsFeatureUnlocked(g_ActiveSaveSlot, 9) == 0) {
                        ok = 0;
                    } else if (picked == 0xb1 && SaveSystem_IsFeatureUnlocked(g_ActiveSaveSlot, 10) == 0) {
                        ok = 0;
                    }
                } while (ok == 0);
                self->f72c[self->f770++] = 0xad;
                self->f72c[self->f770++] = picked;
            }
            if (g_CheckSessionSubFlag != 0) {
                self->f72c[self->f770++] = 0x16;
            }
        } else {
            self->f72c[self->f770++] = 0x9d;
        }

        p = AppHeap_AllocObj(0x860);
        if (p) {
            p = DocDialog_Create(p, g_AppMode, self->f72c[0], a_20, b_24, 1, 0, 1, 0);
        }
        self->f6e8 = p;
        DocDialog_Init(self->f6e8);
        DocDialog_SetStringArg(self->f6e8, 0, Text_GetSceneTitle(g_LastGameSceneId));
        if (slot_18 != -1) {
            DocDialog_LoadPlayerNameTag(self->f6e8, slot_18);
        }

        if (self->fea0 == 0x4f) {
            Scene39C10 *s = (Scene39C10 *)AppHeap_AllocObj(0x9d4);
            if (s) {
                s = ResultGraph_Create(s);
            }
            self->fe9c = s;
            ResultGraph_InitScene(self->fe9c);
            self->fe9c->f7e4 = 0;
            self->fe9c->f7e8 = 0;
            self->f6f0 = 1;
        } else {
            SpeedRankAnim_LoadAndInit(self->f794, self, 1, 0);
            SpriteGroup_LoadSlot(self, 1, 1, data_020ce668, data_020ce684);
            SpriteGroup_SetSlotCharOffset(self, 1, 1, 0x300);
            FileLoader_LoadWithCallback(data_020ce6a0, (void *)GXS_LoadOBJ, 0, 0, 0);
            FileLoader_LoadWithCallback(Locale_FormatAssetPath(data_020ce6cc, -1), (void *)GXS_LoadOBJ, 0, 0x6000, 0);
            FileLoader_LoadWithCallback(data_020ce6ec, (void *)GXS_LoadOBJPltt, 0, 0, 0);
            FileLoader_LoadWithCallback(data_020ce708, (void *)GXS_LoadOBJPltt, 0, 0x20, 0x20);
            FileLoader_LoadWithCallback(data_020ce734, (void *)Gfx_LoadSubBg1Scr, 0, 0, 0x800);
            REG_DISPCNT_SUB = (REG_DISPCNT_SUB & ~0x1f00) | 0x1000;
        }

        self->f70c = self->f6cc;
        TouchBtnMgr_AddButton(self->f290, self->f6cc++, 0, 0xe0, 0x80, 0x20, 0x40);
        break;
    }
    case 0x50: {
        s32 a_28;
        s32 b_2c;
        s32 c_30;
        s32 count;
        s32 i;
        char *str;
        void *p;

        self->f6fc = 1;
        KawashimaScene_GetGameBannerInfo(g_LastGameSceneId, &a_28, &b_2c);
        self->f770 = 0;
        self->f778 = 0;
        {
            s32 diff = (*g_ProfileMetaSaves[g_ActiveSaveSlot])->f14 - g_PrevUnlockFlags;
            self->f774 = diff;
            count = MATH_CountPopulation(diff);
        }
        for (i = 0; i < count; i++) {
            self->f72c[self->f770++] = 0x9e;
        }
        str = Text_PopUnlockMessage(self, &self->f774, self->f72c, &c_30);

        p = AppHeap_AllocObj(0x860);
        if (p) {
            p = DocDialog_Create(p, g_AppMode, self->f72c[0], a_28, b_2c, 1, 0, 1, 0);
        }
        self->f6e8 = p;
        DocDialog_Init(self->f6e8);
        DocDialog_SetStringArg(self->f6e8, 0, str);
        DocDialog_SetIntArg(self->f6e8, 2, c_30, 0);

        MenuBg_LoadHeaderBelt((void *)Gfx_LoadSubBg0Scr, 0, (void *)GXS_LoadBG0Char, 0, 0, 1, (void *)GXS_LoadBGPltt, g_AppMode, 0);
        FileLoader_LoadWithCallback(Locale_FormatAssetPath(data_020ce75c, -1), (void *)GXS_LoadOBJ, 0, 0x6000, 0);
        FileLoader_LoadWithCallback(data_020ce77c, (void *)GXS_LoadOBJPltt, 0, 0, 0);
        SpriteGroup_Init(self);
        SpriteGroup_LoadSlot(self, 1, 1, data_020ce798, data_020ce7b4);
        SpriteGroup_SetSlotCharOffset(self, 1, 1, 0x300);

        REG_DISPCNT_SUB = (REG_DISPCNT_SUB & ~0x1f00) | 0x1100;
        self->f70c = self->f6cc;
        TouchBtnMgr_AddButton(self->f290, self->f6cc++, 0, 0xe0, 0x80, 0x20, 0x40);
        break;
    }
    case 0x57:
    case 0x58: {
        void *p;
        switch (self->fea0) {
        case 0x57:
            p = AppHeap_AllocObj(0x860);
            if (p) {
                p = DocDialog_Create(p, g_AppMode, 5, 2, 5, 1, 0, 1, 0);
            }
            self->f6e8 = p;
            break;
        case 0x58:
            p = AppHeap_AllocObj(0x860);
            if (p) {
                p = DocDialog_Create(p, g_AppMode, 6, 2, 5, 1, 0, 1, 0);
            }
            self->f6e8 = p;
            break;
        }
        DocDialog_Init(self->f6e8);

        REG_DISPCNT_SUB &= ~0x00300010;
        MenuBg_LoadHeaderBelt((void *)Gfx_LoadSubBg0Scr, 0, (void *)GXS_LoadBG0Char, 0, 0, 2, (void *)GXS_LoadBGPltt, g_AppMode, 0);

        FileLoader_LoadWithCallback(data_020ce7d0, (void *)GXS_LoadBG1Char, 0, 0, 0);
        FileLoader_LoadWithCallback(data_020ce7ec, (void *)Gfx_LoadSubBg1Scr, 0, 0, 0);
        FileLoader_LoadWithCallback(data_020ce808, (void *)GXS_LoadBG2Char, 0, 0, 0);
        FileLoader_LoadWithCallback(data_020ce824, (void *)Gfx_LoadSubBg2Scr, 0, 0, 0);
        FileLoader_LoadWithCallback(data_020ce840, (void *)GXS_LoadBGPltt, 0, 0, 0xc0);
        FileLoader_LoadWithCallback(Locale_FormatAssetPath(data_020ce85c, -1), (void *)GXS_LoadOBJ, 0, 0x6000, 0);
        FileLoader_LoadWithCallback(data_020ce87c, (void *)GXS_LoadOBJPltt, 0, 0, 0);

        SpriteGroup_Init(self);
        SpriteGroup_LoadSlot(self, 1, 1, data_020ce898, data_020ce8b4);
        SpriteGroup_SetSlotCharOffset(self, 1, 1, 0x300);

        self->f70c = self->f6cc;
        TouchBtnMgr_AddButton(self->f290, self->f6cc++, 0, 0xe0, 0x80, 0x20, 0x40);
        self->f708 = self->f6cc;
        {
            s32 *p = &self->f6cc;
            TouchBtnMgr_AddButton(self->f290, (*p)++, 0, 0xe0, 8, 0x20, 0x40);
        }

        REG_BG0CNT_SUB = (REG_BG0CNT_SUB & ~3) | 2;
        REG_BG1CNT_SUB = (REG_BG1CNT_SUB & ~3) | 1;
        REG_BG2CNT_SUB &= ~3;
        REG_DISPCNT_SUB = (REG_DISPCNT_SUB & ~0x1f00) | 0x1100;
        break;
    }
    case 0x42:
    case 0x5b:
    case 0x5c:
    case 0x65:
    case 0x80:
    case 0x81:
    case 0x82:
    case 0x83:
    case 0x84: {
        s32 col = 2;
        s32 is_sudoku = 0;
        void *p;

        switch (self->fea0) {
        case 0x5b:
            p = AppHeap_AllocObj(0x860);
            if (p) {
                p = DocDialog_Create(p, g_AppMode, 7, 3, 2, 1, 0, 1, 0);
            }
            self->f6e8 = p;
            break;
        case 0x5c:
            p = AppHeap_AllocObj(0x860);
            if (p) {
                p = DocDialog_Create(p, g_AppMode, 0x13, 3, 2, 1, 0, 1, 0);
            }
            self->f6e8 = p;
            break;
        case 0x65:
            if (g_PlayMode == PLAY_MODE_BRAIN_AGE_CHECK) {
                if (g_CheckSessionStateFlag != 0) {
                    p = AppHeap_AllocObj(0x860);
                    if (p) {
                        p = DocDialog_Create(p, g_AppMode, 0xde, 2, 6, 1, 0, 1, 0);
                    }
                    self->f6e8 = p;
                } else if (SaveSystem_HasPlayedGameToday(g_ActiveSaveSlot, 9) != 0) {
                    p = AppHeap_AllocObj(0x860);
                    if (p) {
                        p = DocDialog_Create(p, g_AppMode, 0x4a, 2, 6, 1, 0, 1, 0);
                    }
                    self->f6e8 = p;
                } else {
                    p = AppHeap_AllocObj(0x860);
                    if (p) {
                        p = DocDialog_Create(p, g_AppMode, 0x49, 2, 6, 1, 0, 1, 0);
                    }
                    self->f6e8 = p;
                }
            } else {
                p = AppHeap_AllocObj(0x860);
                if (p) {
                    p = DocDialog_Create(p, g_AppMode, 8, 1, 3, 1, 0, 1, 0);
                }
                self->f6e8 = p;
            }
            break;
        case 0x42: {
            s32 a_34;
            s32 b_38;
            KawashimaScene_GetGameBannerInfo(g_LastGameSceneId, &a_34, &b_38);
            p = AppHeap_AllocObj(0x860);
            if (p) {
                p = DocDialog_Create(p, g_AppMode, 0x79, a_34, b_38, 1, 0, 1, 0);
            }
            self->f6e8 = p;
            col = 0;
            break;
        }
        case 0x80:
        case 0x81:
        case 0x82:
        case 0x83:
        case 0x84: {
            Sub378 *sub = g_SudokuPuzzleList;
            col = 0;
            switch (self->fea0) {
            case 0x80:
                p = AppHeap_AllocObj(0x860);
                if (p) {
                    p = DocDialog_Create(p, g_AppMode, 0xfb, 5, sub->f4 + 1, 1, 0, 1, 0);
                }
                self->f6e8 = p;
                self->f6bc = 1;
                col = 2;
                break;
            case 0x81:
                p = AppHeap_AllocObj(0x860);
                if (p) {
                    p = DocDialog_Create(p, g_AppMode, 0xfc, 5, sub->f4 + 1, 1, 0, 1, 0);
                }
                self->f6e8 = p;
                break;
            case 0x82:
            case 0x83:
                p = AppHeap_AllocObj(0x860);
                if (p) {
                    p = DocDialog_Create(p, g_AppMode, 0xfd, 5, 0, 1, 0, 1, 0);
                }
                self->f6e8 = p;
                break;
            case 0x84:
                p = AppHeap_AllocObj(0x860);
                if (p) {
                    p = DocDialog_Create(p, g_AppMode, 0xfe, 5, 0, 1, 0, 1, 0);
                }
                self->f6e8 = p;
                break;
            }
            is_sudoku = 1;
            break;
        }
        }

        DocDialog_Init(self->f6e8);
        REG_DISPCNT_SUB &= ~0x00300010;
        MenuBg_LoadHeaderBelt((void *)Gfx_LoadSubBg0Scr, 0, (void *)GXS_LoadBG0Char, 0, 0, col, (void *)GXS_LoadBGPltt, g_AppMode, 0);

        if (is_sudoku != 0) {
            if (self->fea0 == 0x84) {
                FileLoader_LoadWithCallback(data_020ce8d0, (void *)GXS_LoadOBJ, 0, 0x4000, 0);
                FileLoader_LoadWithCallback(Locale_FormatAssetPath(data_020ce8f4, -1), (void *)GXS_LoadOBJ, 0, 0, 0);
                FileLoader_LoadWithCallback(data_020ce91c, (void *)GXS_LoadOBJPltt, 0, 0, 0);
            } else {
                FileLoader_LoadWithCallback(data_020ce93c, (void *)GXS_LoadOBJ, 0, 0x2000, 0);
                FileLoader_LoadWithCallback(Locale_FormatAssetPath(data_020ce960, -1), (void *)GXS_LoadOBJ, 0, 0, 0);
                FileLoader_LoadWithCallback(data_020ce988, (void *)GXS_LoadOBJPltt, 0, 0, 0);
            }
        } else {
            FileLoader_LoadWithCallback(Locale_FormatAssetPath(data_020ce9a4, -1), (void *)GXS_LoadOBJ, 0, 0, 0);
            FileLoader_LoadWithCallback(data_020ce9c8, (void *)GXS_LoadOBJPltt, 0, 0, 0x1a0);
        }

        FileLoader_LoadWithCallback(Locale_FormatAssetPath(data_020ce9e4, -1), (void *)GXS_LoadOBJ, 0, 0x7000, 0x1000);
        FileLoader_LoadWithCallback(data_020cea04, (void *)GXS_LoadOBJPltt, 0x1a0, 0x1a0, 0x40);

        SpriteGroup_Init(self);
        if (is_sudoku != 0) {
            if (self->fea0 == 0x84) {
                SpriteGroup_LoadSlot(self, 1, 0, data_020cea20, data_020cea44);
            } else {
                SpriteGroup_LoadSlot(self, 1, 0, data_020cea68, data_020cea88);
            }
        } else {
            SpriteGroup_LoadSlot(self, 1, 0, data_020ceaa8, data_020ceac8);
        }
        SpriteGroup_LoadSlot(self, 1, 1, data_020ceae8, data_020ceb04);
        SpriteGroup_SetSlotCharOffset(self, 1, 1, 0x380);

        TouchBtnMgr_AddButton(self->f290, self->f6cc++, 1, 0x90, 0x60, 0x18, 0x38);
        TouchBtnMgr_AddButton(self->f290, self->f6cc++, 1, 0x50, 0x60, 0x18, 0x38);

        self->f70c = self->f6cc;
        TouchBtnMgr_AddButton(self->f290, self->f6cc++, 0, 0xe0, 0x80, 0x20, 0x40);
        self->f708 = self->f6cc;
        {
            s32 *p = &self->f6cc;
            TouchBtnMgr_AddButton(self->f290, (*p)++, 0, 0xe0, 8, 0x20, 0x40);
        }

        REG_DISPCNT_SUB = (REG_DISPCNT_SUB & ~0x1f00) | 0x1100;
        if (g_ActiveSaveSlot >= 4) {
            g_ActiveSaveSlot = 0;
        }
        break;
    }
    case 10: {
        void *p = AppHeap_AllocObj(0x860);
        if (p) {
            p = DocDialog_Create(p, g_AppMode, 0xd0, 0, 6, 1, 0, 1, 0);
        }
        self->f6e8 = p;
        DocDialog_Init(self->f6e8);

        REG_DISPCNT_SUB &= ~0x00300010;
        MenuBg_LoadHeaderBelt((void *)Gfx_LoadSubBg0Scr, 0, (void *)GXS_LoadBG0Char, 0, 0, 3, (void *)GXS_LoadBGPltt, g_AppMode, 0);

        FileLoader_LoadWithCallback(Locale_FormatAssetPath(data_020ceb20, -1), (void *)GXS_LoadOBJ, 0, 0x7000, 0x1000);
        FileLoader_LoadWithCallback(data_020ceb40, (void *)GXS_LoadOBJPltt, 0, 0, 0);
        SpriteGroup_Init(self);
        SpriteGroup_LoadSlot(self, 1, 1, data_020ceb5c, data_020ceb78);
        SpriteGroup_SetSlotCharOffset(self, 1, 1, 0x380);

        g_WhCommCtx->f10 = 4;
        WhComm_SetSendPacket(g_WhCommCtx, 0, 0);
        REG_DISPCNT_SUB = (REG_DISPCNT_SUB & ~0x1f00) | 0x1100;
        break;
    }
    case 0x66:
    case 0x6a: {
        s32 a_3c;
        s32 b_40;
        void *p;

        KawashimaScene_GetGameBannerInfo(g_LastGameSceneId, &a_3c, &b_40);
        switch (self->fea0) {
        case 0x66:
            if (g_AppMode == APP_MODE_QUICK_PLAY) {
                p = AppHeap_AllocObj(0x860);
                if (p) {
                    p = DocDialog_Create(p, g_AppMode, 0xdd, 3, 1, 1, 0, 1, 0);
                }
                self->f6e8 = p;
            } else {
                p = AppHeap_AllocObj(0x860);
                if (p) {
                    p = DocDialog_Create(p, g_AppMode, 0xdd, a_3c, b_40, 1, 0, 1, 0);
                }
                self->f6e8 = p;
            }
            break;
        case 0x6a:
            p = AppHeap_AllocObj(0x860);
            if (p) {
                p = DocDialog_Create(p, g_AppMode, 0x6d, a_3c, b_40, 1, 0, 1, 0);
            }
            self->f6e8 = p;
            break;
        }
        DocDialog_Init(self->f6e8);

        REG_DISPCNT_SUB &= ~0x00300010;
        MenuBg_LoadHeaderBelt((void *)Gfx_LoadSubBg0Scr, 0, (void *)GXS_LoadBG0Char, 0, 0, 1, (void *)GXS_LoadBGPltt, g_AppMode, 0);

        FileLoader_LoadWithCallback(Locale_FormatAssetPath(data_020ceb94, -1), (void *)GXS_LoadOBJ, 0, 0x7000, 0x1000);
        FileLoader_LoadWithCallback(data_020cebb4, (void *)GXS_LoadOBJPltt, 0, 0, 0);
        if (self->fea0 == 0x66) {
            FileLoader_LoadWithCallback(data_020cebd0, (void *)GXS_LoadBG1Char, 0, 0, 0);
            FileLoader_LoadWithCallback(data_020cebf0, (void *)Gfx_LoadSubBg1Scr, 0, 0, 0);
            FileLoader_LoadWithCallback(data_020cec10, (void *)GXS_LoadBGPltt, 0, 0, 0x20);
        }

        SpriteGroup_Init(self);
        SpriteGroup_LoadSlot(self, 1, 1, data_020cec30, data_020cec4c);
        SpriteGroup_SetSlotCharOffset(self, 1, 1, 0x380);

        self->f70c = self->f6cc;
        TouchBtnMgr_AddButton(self->f290, self->f6cc++, 0, 0xe0, 0x80, 0x20, 0x40);
        self->f708 = self->f6cc;
        {
            s32 *p = &self->f6cc;
            TouchBtnMgr_AddButton(self->f290, (*p)++, 0, 0xe0, 8, 0x20, 0x40);
        }

        if (self->fea0 == 0x66) {
            REG_BG0CNT_SUB = (REG_BG0CNT_SUB & ~3) | 1;
            REG_BG1CNT_SUB &= ~3;
            REG_DISPCNT_SUB = (REG_DISPCNT_SUB & ~0x1f00) | 0x1300;
        } else {
            REG_DISPCNT_SUB = (REG_DISPCNT_SUB & ~0x1f00) | 0x1100;
        }
        break;
    }
    case 0x5d:
    case 0x69: {
        void *p;
        switch (self->fea0) {
        case 0x5d:
            p = AppHeap_AllocObj(0x860);
            if (p) {
                p = DocDialog_Create(p, g_AppMode, 0x11, 3, 2, 1, 0, 1, 0);
            }
            self->f6e8 = p;
            DocDialog_Init(self->f6e8);
            MenuBg_LoadHeaderBelt((void *)Gfx_LoadSubBg0Scr, 0, (void *)GXS_LoadBG0Char, 0, 0, 1, (void *)GXS_LoadBGPltt, g_AppMode, 0);
            break;
        case 0x69: {
            s32 a_44;
            s32 b_48;
            s32 msg;
            KawashimaScene_GetGameBannerInfo(g_LastGameSceneId, &a_44, &b_48);
            switch (g_LastGameSceneId) {
            case 0x6e:
                msg = 0xaa;
                break;
            case 0x2c:
                msg = 0xab;
                break;
            default:
                msg = 0xac;
                break;
            }
            p = AppHeap_AllocObj(0x860);
            if (p) {
                p = DocDialog_Create(p, g_AppMode, msg, a_44, b_48, 1, 0, 1, 0);
            }
            self->f6e8 = p;
            DocDialog_Init(self->f6e8);
            {
                s32 arg = g_AppMode;
                MenuBg_LoadHeaderBelt((void *)Gfx_LoadSubBg0Scr, 0, (void *)GXS_LoadBG0Char, 0, 0,
                              Locale_GetLanguage(-1) == 4 ? 0 : 2, (void *)GXS_LoadBGPltt, arg, 0);
            }
            break;
        }
        }

        REG_DISPCNT_SUB &= ~0x00300010;
        switch (self->fea0) {
        case 0x5d:
            FileLoader_LoadWithCallback(Locale_FormatAssetPath(data_020cec68, -1), (void *)GXS_LoadOBJ, 0, 0, 0);
            FileLoader_LoadWithCallback(data_020cec8c, (void *)GXS_LoadOBJPltt, 0, 0, 0x1a0);
            SpriteGroup_Init(self);
            SpriteGroup_LoadSlot(self, 1, 0, data_020ceca8, data_020cecc8);
            break;
        case 0x69:
            FileLoader_LoadWithCallback(data_020cece8, (void *)GXS_LoadOBJ, 0, 0, 0);
            FileLoader_LoadWithCallback(Locale_FormatAssetPath(data_020ced08, -1), (void *)GXS_LoadOBJ, 0, 0x3000, 0);
            FileLoader_LoadWithCallback(data_020ced2c, (void *)GXS_LoadOBJPltt, 0, 0, 0);
            SpriteGroup_Init(self);
            SpriteGroup_LoadSlot(self, 1, 0, data_020ced4c, data_020ced68);
            break;
        }

        FileLoader_LoadWithCallback(Locale_FormatAssetPath(data_020ced84, -1), (void *)GXS_LoadOBJ, 0, 0x7000, 0x1000);
        FileLoader_LoadWithCallback(data_020ceda4, (void *)GXS_LoadOBJPltt, 0x120, 0x120, 0xe0);
        SpriteGroup_LoadSlot(self, 1, 1, data_020cedc0, data_020ceddc);
        SpriteGroup_SetSlotCharOffset(self, 1, 1, 0x380);

        TouchBtnMgr_AddButton(self->f290, self->f6cc++, 1, 0x78, 0x60, 0x20, 0x50);
        self->f70c = self->f6cc;
        TouchBtnMgr_AddButton(self->f290, self->f6cc++, 0, 0xe0, 0x80, 0x20, 0x40);
        self->f708 = self->f6cc;
        {
            s32 *p = &self->f6cc;
            TouchBtnMgr_AddButton(self->f290, (*p)++, 0, 0xe0, 8, 0x20, 0x40);
        }

        REG_DISPCNT_SUB = (REG_DISPCNT_SUB & ~0x1f00) | 0x1100;
        break;
    }
    case 0x5a:
    case 0x64:
    case 0x67:
    case 0x7e:
    case 0x89:
    case 0x8a:
    case 0x8b: {
        s32 msg = 2;
        s32 age = 0;
        s32 has_mood = 0;
        s32 mood = 0;
        s32 col = 2;
        void *p;

        if (Rng_Next(100) < 50) {
            has_mood = 1;
        }
        switch (self->fea0) {
        case 0x5a:
            msg = 2;
            break;
        case 0x64:
            msg = 0x18;
            break;
        case 0x7e:
            msg = 0xeb;
            break;
        case 0x89:
            msg = 0xff;
            break;
        case 0x8a:
            msg = 0x100;
            break;
        case 0x8b:
            msg = 0x101;
            break;
        case 0x67: {
            SaveTime t;
            if (RTC_GetTime(&t) == 0) {
                SaveDate d;
                SaveProf *prof = *g_ProfileHeaderSaves[g_ActiveSaveSlot];
                u32 yr = prof->f0;
                u32 mo = prof->f2;
                u32 dy = prof->f3;
                if (RTC_GetDate(&d) == 0) {
                    u32 prev = SaveSystem_AddDaysToDate((u8)d.year, (u8)mo, (u8)dy, -1);
                    u32 pmo = (prev >> 8) & 0xff;
                    u32 pdy = prev & 0xff;
                    if (yr < d.year + 2000 && mo == d.month && dy == d.day) {
                        age = (d.year + 2000) - yr;
                        msg = 0x26;
                        has_mood = 0;
                    } else if (pmo == d.month && pdy == d.day) {
                        msg = 0x27;
                        has_mood = 0;
                    } else if (d.month == 1 && d.day == 1) {
                        msg = 0x24;
                        has_mood = 0;
                    } else if (d.month == 12 && d.day == 25) {
                        msg = 0x25;
                        has_mood = 0;
                    } else {
                        msg = Text_GetTimeOfDayMsgId(&t);
                    }
                    self->f6bc = -(Rng_Next(2) == 0);
                } else {
                    msg = 2;
                }
                if (t.hour >= 5 && t.hour < 10) {
                    mood = 1;
                    has_mood = 1;
                } else if (t.hour >= 10 && t.hour < 16) {
                } else if (t.hour >= 16 && t.hour < 18) {
                    mood = 2;
                    has_mood = 1;
                } else if (t.hour >= 18 && t.hour < 23) {
                    mood = 0;
                } else if (t.hour == 23 || t.hour < 5) {
                    mood = 3;
                    if (has_mood != 0) {
                        msg = 0x1e;
                    }
                }
            } else {
                msg = 2;
            }
            self->f700 = SaveSystem_CheckDailyEvent(g_ActiveSaveSlot);
            break;
        }
        }

        if (self->fea0 == 0x89 || self->fea0 == 0x8a || self->fea0 == 0x8b) {
            p = AppHeap_AllocObj(0x860);
            if (p) {
                p = DocDialog_Create(p, g_AppMode, msg, 5, g_LastResultCount + 1, 1, 0, 1, 0);
            }
            self->f6e8 = p;
            col = 1;
            self->f6fc = 1;
        } else if (g_AppMode == APP_MODE_DAILY_TRAINING && g_PlayMode == PLAY_MODE_SUDOKU) {
            p = AppHeap_AllocObj(0x860);
            if (p) {
                p = DocDialog_Create(p, g_AppMode, msg, 5, 0, 1, 0, 1, 0);
            }
            self->f6e8 = p;
        } else {
            p = AppHeap_AllocObj(0x860);
            if (p) {
                p = DocDialog_Create(p, g_AppMode, msg, 0, 4, 1, 0, 1, 0);
            }
            self->f6e8 = p;
        }
        DocDialog_Init(self->f6e8);
        if (has_mood != 0) {
            DocDialog_SetKawashimaLight(self->f6e8, mood);
        }
        if (msg == 0x26) {
            DocDialog_SetIntArg(self->f6e8, 3, age, 0);
        }

        REG_DISPCNT_SUB &= ~0x00300010;
        MenuBg_LoadHeaderBelt((void *)Gfx_LoadSubBg0Scr, 0, (void *)GXS_LoadBG0Char, 0, 0, col, (void *)GXS_LoadBGPltt, g_AppMode, 0);

        FileLoader_LoadWithCallback(Locale_FormatAssetPath(data_020cedf8, -1), (void *)GXS_LoadOBJ, 0, 0x6000, 0);
        FileLoader_LoadWithCallback(data_020cee18, (void *)GXS_LoadOBJPltt, 0, 0, 0);
        SpriteGroup_Init(self);
        SpriteGroup_LoadSlot(self, 1, 1, data_020cee34, data_020cee50);
        SpriteGroup_SetSlotCharOffset(self, 1, 1, 0x300);

        self->f70c = self->f6cc;
        TouchBtnMgr_AddButton(self->f290, self->f6cc++, 0, 0xe0, 0x80, 0x20, 0x40);
        self->f708 = self->f6cc;
        {
            volatile s32 *p = &self->f6cc;
            TouchBtnMgr_AddButton(self->f290, (*p)++, 0, 0xe0, 8, 0x20, 0x40);
        }

        REG_DISPCNT_SUB = (REG_DISPCNT_SUB & ~0x1f00) | 0x1100;
        break;
    }
    case 0x62:
    case 0x63: {
        void *p;
        switch (self->fea0) {
        case 0x63:
            p = AppHeap_AllocObj(0x860);
            if (p) {
                p = DocDialog_Create(p, g_AppMode, 0xdb, 0, 6, 1, 0, 1, 0);
            }
            self->f6e8 = p;
            break;
        case 0x62:
            if (g_PlayMode == PLAY_MODE_SUDOKU) {
                p = AppHeap_AllocObj(0x860);
                if (p) {
                    p = DocDialog_Create(p, g_AppMode, 0x48, 5, 0, 1, 0, 1, 0);
                }
                self->f6e8 = p;
            } else {
                p = AppHeap_AllocObj(0x860);
                if (p) {
                    p = DocDialog_Create(p, g_AppMode, 0x48, 0, 4, 1, 0, 1, 0);
                }
                self->f6e8 = p;
            }
            break;
        }
        DocDialog_Init(self->f6e8);

        REG_DISPCNT_SUB &= ~0x00300010;
        {
            s32 arg = g_AppMode;
            MenuBg_LoadHeaderBelt((void *)Gfx_LoadSubBg0Scr, 0, (void *)GXS_LoadBG0Char, 0, 0,
                          self->fea0 == 0x63 ? 3 : 1, (void *)GXS_LoadBGPltt, arg, 0);
        }

        FileLoader_LoadWithCallback(Locale_FormatAssetPath(data_020cee6c, -1), (void *)GXS_LoadOBJ, 0, 0x6000, 0);
        FileLoader_LoadWithCallback(data_020cee8c, (void *)GXS_LoadOBJPltt, 0, 0, 0);
        SpriteGroup_Init(self);
        SpriteGroup_LoadSlot(self, 1, 1, data_020ceea8, data_020ceec4);
        SpriteGroup_SetSlotCharOffset(self, 1, 1, 0x300);

        self->f70c = self->f6cc;
        TouchBtnMgr_AddButton(self->f290, self->f6cc++, 0, 0xe0, 0x80, 0x20, 0x40);
        self->f708 = self->f6cc;
        {
            s32 *p = &self->f6cc;
            TouchBtnMgr_AddButton(self->f290, (*p)++, 0, 0xe0, 8, 0x20, 0x40);
        }

        REG_DISPCNT_SUB = (REG_DISPCNT_SUB & ~0x1f00) | 0x1100;
        break;
    }
    case 0x41: {
        s32 scene_id = g_LastGameSceneId;
        s32 a_4c;
        s32 b_50;
        s32 msg;
        s32 id1;
        s32 id2;
        s32 i;
        void *p;

        if (g_AppMode == APP_MODE_QUICK_PLAY) {
            self->f6f4 = 1;
        }
        KawashimaScene_GetGameBannerInfo(scene_id, &a_4c, &b_50);

        if (g_AppMode == APP_MODE_DAILY_TRAINING && g_PlayMode == PLAY_MODE_FIRST_CHECK) {
            msg = (scene_id == 0x1d) ? 9 : 10;
            self->f6bc = -1;
        } else if (g_AppMode == APP_MODE_DAILY_TRAINING && g_PlayMode == PLAY_MODE_BRAIN_AGE_CHECK) {
            if (g_CheckSessionStateFlag != 0) {
                msg = KawashimaScene_GetGuideMsgId(scene_id);
            } else {
                switch (g_BrainAgeCheckStep) {
                case 0:
                    msg = 0x4b;
                    break;
                case 1:
                    msg = 0x4c;
                    break;
                case 2:
                    msg = 0x4d;
                    break;
                }
                self->f6bc = -1;
            }
        } else if (g_AppMode == APP_MODE_QUICK_PLAY) {
            msg = (g_PlayMode == PLAY_MODE_QUICK_STROOP) ? 0xd4 : 0xd2;
            self->f6bc = -1;
        } else {
            msg = KawashimaScene_GetGuideMsgId(scene_id);
        }

        if (g_AppMode == APP_MODE_QUICK_PLAY) {
            a_4c = 3;
            if (g_PlayMode == PLAY_MODE_QUICK_STROOP) {
                b_50 = 1;
            } else {
                b_50 = 0;
            }
        } else if (g_AppMode == APP_MODE_DAILY_TRAINING && g_PlayMode == PLAY_MODE_FIRST_CHECK) {
            a_4c = 3;
            b_50 = 2;
        }

        p = AppHeap_AllocObj(0x860);
        if (p) {
            p = DocDialog_Create(p, g_AppMode, msg, a_4c, b_50, 1, 0, 1, 0);
        }
        self->f6e8 = p;
        DocDialog_Init(self->f6e8);

        if (g_AppMode == APP_MODE_DAILY_TRAINING && g_PlayMode == PLAY_MODE_BRAIN_AGE_CHECK) {
            DocDialog_SetStringArg(self->f6e8, 0, Text_GetSceneTitle(g_LastGameSceneId));
        }

        REG_DISPCNT_SUB &= ~0x00300010;
        REG_BG0CNT_SUB = (REG_BG0CNT_SUB & 0x43) | 0x1c00;
        REG_BG1CNT_SUB = (REG_BG1CNT_SUB & 0x43) | 0x1d08;
        REG_BG2CNT_SUB = (REG_BG2CNT_SUB & 0x43) | 0x1e10;
        REG_BG3CNT_SUB = (REG_BG3CNT_SUB & 0x43) | 0x1f18;

        MenuBg_LoadHeaderBelt((void *)Gfx_LoadSubBg1Scr, 0, (void *)GXS_LoadBG1Char, 0, 0, 2, (void *)GXS_LoadBGPltt, g_AppMode, 1);
        FileLoader_LoadWithCallback(data_020ceee0, (void *)GXS_LoadBGPltt, 0, 0, 0x180);

        if (self->f6f4 != 0) {
            HW_DB_BG_PLTT_VU16[0x62] = 0x7fff;
        } else {
            const char *ch_path;
            const char *sc_path;
            KawashimaScene_GetGuideGfxPaths(scene_id, &ch_path, &sc_path);
            FileLoader_LoadWithCallback(ch_path, (void *)GXS_LoadBG0Char, 0, 0, 0);
            FileLoader_LoadWithCallback(data_020cef00, (void *)GXS_LoadBG0Char, 0, 0x6000, 0x1000);
            if (scene_id == 0x10 || scene_id == 0x11 || scene_id == 0x12) {
                KawashimaScene_PatchGuideEraseTiles(self);
            }
            FileLoader_LoadWithCallback(sc_path, (void *)Gfx_LoadSubBg0Scr, 0, 0, 0);
        }

        MI_DmaFill32(GXi_DmaId, G2S_GetBG3CharPtr(), 0, 0x4000);
        FileLoader_LoadWithCallback(Locale_FormatAssetPath(data_020cef24, -1), (void *)GXS_LoadBG3Char, 0, 0, 0);
        if (self->f6f4 != 0) {
            FileLoader_LoadWithCallback(Locale_FormatAssetPath(data_020cef4c, -1), (void *)Gfx_LoadSubBg3Scr, 0, 0, 0);
        } else {
            FileLoader_LoadWithCallback(Locale_FormatAssetPath(data_020cef74, -1), (void *)Gfx_LoadSubBg3Scr, 0, 0, 0);
        }

        Gfx_SetSubBg3Offset(0, 4);
        {
            void *tm = AppHeap_AllocObj(0xf8);
            if (tm != 0) {
                void *v0 = G2S_GetBG2CharPtr();
                void *v1 = G2S_GetBG2ScrPtr();
                tm = TextMgr_Create(tm, 0, 0, 0, v0, v1, 8, 0, 1, data_020cef9c);
            }
            self->f6ec = tm;
        }
        TextMgr_LoadPalette(0, 8, 1, 8, 1);
        TextMgr_ClearWindow(self->f6ec, 0, 1);

        id1 = -1;
        id2 = -1;
        switch (scene_id) {
        case 0x10:
        case 0x11:
        case 0x12:
            id1 = 5;
            id2 = 6;
            break;
        case 0x47:
            id1 = 0xb;
            id2 = 0xc;
            break;
        case 0x6e:
            id1 = 7;
            id2 = 8;
            break;
        case 0x2c:
            id1 = 0x1e;
            id2 = 0x1f;
            break;
        case 0x2d:
            id1 = 0xd;
            break;
        case 0x44:
            id1 = 9;
            id2 = 10;
            break;
        case 0x13:
            id2 = 0xf;
            break;
        case 0x20:
            id1 = 0x10;
            id2 = 0x11;
            break;
        case 0x2a:
            id1 = 0x12;
            id2 = 0x13;
            break;
        case 0x1b:
        case 0x1c:
        case 0x1d:
            id2 = 0x16;
            break;
        case 0x28:
        case 0x29:
            id1 = 0x1a;
            id2 = 0x1b;
            break;
        case 0x27:
            id1 = 0x18;
            id2 = 0x19;
            break;
        case 0x31:
            id1 = 0x1c;
            id2 = 0x1d;
            break;
        }

        TextMgr_SetStringTag(self->f6ec, 0, data_020cefbc);
        if (id1 != -1) {
            s32 lines = TextMgr_CountLines(self->f6ec, TextMgr_DrawMessageById(self->f6ec, 0, -id1, 0, 0, 0, 1, 1, 0x60, 0x80));
            TextMgr_DrawMessageById(self->f6ec, 0, id1, lines > 0 ? 0xc7 : 0xbe, 0x10, 0, 1, 1, 0x60, 0x80);
            self->f77c = lines > 0 ? 0 : -0x9000;
        }
        if (id2 != -1) {
            s32 lines = TextMgr_CountLines(self->f6ec, TextMgr_DrawMessageById(self->f6ec, 0, -id2, 0, 0, 0, 1, 1, 0x60, 0x80));
            TextMgr_DrawMessageById(self->f6ec, 0, id2, lines > 0 ? 0x17 : 0xe, 0x10, 0, 1, 1, 0x60, 0x80);
            self->f780 = lines > 0 ? 0 : -0x9000;
        }

        if (self->f6f4 != 0) {
            FileLoader_LoadWithCallback(data_020cefc0, (void *)GXS_LoadOBJ, 0, 0, 0);
            FileLoader_LoadWithCallback(Locale_FormatAssetPath(data_020cefdc, -1), (void *)GXS_LoadOBJ, 0, 0, 0);
            FileLoader_LoadWithCallback(Locale_FormatAssetPath(data_020ceffc, -1), (void *)GXS_LoadOBJ, 0, 0x7000, 0);
            FileLoader_LoadWithCallback(data_020cf01c, (void *)GXS_LoadOBJPltt, 0, 0, 0);
            SpriteGroup_Init(self);
            SpriteGroup_LoadSlot(self, 1, 0, data_020cf038, data_020cf054);
            SpriteGroup_LoadSlot(self, 1, 1, data_020cf070, data_020cf08c);
        } else {
            FileLoader_LoadWithCallback(data_020cf0a8, (void *)GXS_LoadOBJ, 0, 0, 0);
            FileLoader_LoadWithCallback(Locale_FormatAssetPath(data_020cf0c8, -1), (void *)GXS_LoadOBJ, 0, 0x3000, 0);
            if (g_AppMode == APP_MODE_DAILY_TRAINING && g_PlayMode == PLAY_MODE_BRAIN_AGE_CHECK) {
                if (g_BrainAgeCheckStep == 0) {
                    FileLoader_LoadWithCallback(Locale_FormatAssetPath(data_020cf0ec, -1), (void *)GXS_LoadOBJ, 0, 0x7000, 0x1000);
                } else {
                    FileLoader_LoadWithCallback(Locale_FormatAssetPath(data_020cf10c, -1), (void *)GXS_LoadOBJ, 0, 0x7000, 0x1000);
                }
            } else {
                FileLoader_LoadWithCallback(Locale_FormatAssetPath(data_020cf12c, -1), (void *)GXS_LoadOBJ, 0, 0x7000, 0x1000);
            }
            FileLoader_LoadWithCallback(data_020cf14c, (void *)GXS_LoadOBJPltt, 0, 0, 0);
            SpriteGroup_Init(self);
            SpriteGroup_LoadSlot(self, 1, 0, data_020cf16c, data_020cf188);
            SpriteGroup_LoadSlot(self, 1, 1, data_020cf1a4, data_020cf1c0);
        }
        SpriteGroup_SetSlotCharOffset(self, 1, 1, 0x380);

        self->f70c = self->f6cc;
        TouchBtnMgr_AddButton(self->f290, self->f6cc++, 0, 0xe0, 0x80, 0x20, 0x40);
        self->f708 = self->f6cc;
        {
            s32 *p = &self->f6cc;
            TouchBtnMgr_AddButton(self->f290, (*p)++, 0, 0xe0, 8, 0x20, 0x40);
        }
        TouchBtnMgr_AddButton(self->f290, 1000, 0, 0, 0, 0xe0, 0xc0);

        if (g_LastGameSceneId == SCENE_STROOP_50 || g_LastGameSceneId == SCENE_STROOP_50_ALT || g_LastGameSceneId == SCENE_STROOP_20 ||
            g_LastGameSceneId == SCENE_VOICE_CALC || g_LastGameSceneId == SCENE_READING_ALOUD) {
            p = AppHeap_AllocObj(0x44);
            if (p) {
                p = MicRec_Create(p, 0);
            }
            self->fe98 = p;
            if (g_LastGameSceneId == SCENE_VOICE_CALC || g_LastGameSceneId == SCENE_READING_ALOUD) {
                MicRec_SetMode(self->fe98, 1);
            } else {
                MicRec_SetMode(self->fe98, 0);
            }
        }

        for (i = 0; i < 16; i++) {
            HW_DB_BG_PLTT_VU16[i * 16] = 0x7fff;
        }

        REG_BG0CNT_SUB = (REG_BG0CNT_SUB & ~3) | 2;
        REG_BG1CNT_SUB = (REG_BG1CNT_SUB & ~3) | 3;
        REG_BG2CNT_SUB = (REG_BG2CNT_SUB & ~3) | 1;
        REG_BG3CNT_SUB &= ~3;
        G2x_SetBlendAlpha_((volatile u32 *)&REG_BLDCNT_SUB, 8, 0x17, 0, 0x10);

        if (self->f6f4 != 0) {
            REG_DISPCNT_SUB = (REG_DISPCNT_SUB & ~0x1f00) | 0x1a00;
        } else {
            REG_DISPCNT_SUB = (REG_DISPCNT_SUB & ~0x1f00) | 0x1f00;
        }
        break;
    }
    case 0x68: {
        void *p = AppHeap_AllocObj(0x860);
        if (p) {
            p = DocDialog_Create(p, g_AppMode, 0xd6,
                                       g_PlayMode == PLAY_MODE_QUICK_CALC ? 3 : 5,
                                       g_PlayMode == PLAY_MODE_QUICK_CALC ? 0 : 1,
                                       1, 0, 1, 0);
        }
        self->f6e8 = p;
        DocDialog_Init(self->f6e8);

        REG_DISPCNT_SUB &= ~0x00300010;
        FileLoader_LoadWithCallback(Locale_FormatAssetPath(data_020cf1dc, -1), (void *)GXS_LoadBG1Char, 0, 0, 0);
        FileLoader_LoadWithCallback(data_020cf208, (void *)Gfx_LoadSubBg1Scr, 0, 0, 0);

        MI_DmaFill32(GXi_DmaId, G2S_GetBG3CharPtr(), 0, 0x4000);
        FileLoader_LoadWithCallback(Locale_FormatAssetPath(data_020cf234, -1), (void *)GXS_LoadBG3Char, 0, 0, 0);
        FileLoader_LoadWithCallback(Locale_FormatAssetPath(data_020cf25c, -1), (void *)Gfx_LoadSubBg3Scr, 0, 0, 0);
        FileLoader_LoadWithCallback(data_020cf284, (void *)GXS_LoadBGPltt, 0, 0, 0);

        FileLoader_LoadWithCallback(data_020cf2a4, (void *)GXS_LoadOBJ, 0, 0, 0);
        FileLoader_LoadWithCallback(Locale_FormatAssetPath(data_020cf2c0, -1), (void *)GXS_LoadOBJ, 0, 0, 0);
        FileLoader_LoadWithCallback(data_020cf2e0, (void *)GXS_LoadOBJPltt, 0, 0, 0);
        FileLoader_LoadWithCallback(data_020cf2fc, (void *)GXS_LoadOBJ, 0, 0x1000, 0x7000);
        FileLoader_LoadWithCallback(data_020cf31c, (void *)GXS_LoadOBJPltt, 0, 0, 0x180);

        SpriteGroup_Init(self);
        SpriteGroup_LoadSlot(self, 1, 0, data_020cf33c, data_020cf358);
        SpriteGroup_SetSlotCharOffset(self, 1, 0, 0x80);
        SpriteGroup_LoadSlot(self, 1, 1, data_020cf374, data_020cf390);

        MenuBg_LoadHeaderBelt((void *)Gfx_LoadSubBg0Scr, 0, (void *)GXS_LoadBG0Char, 0, 0, 1, (void *)GXS_LoadBGPltt, g_AppMode, 0);

        self->f70c = self->f6cc;
        TouchBtnMgr_AddButton(self->f290, self->f6cc++, 0, 0xe0, 0x80, 0x20, 0x40);
        self->f708 = self->f6cc;
        TouchBtnMgr_AddButton(self->f290, 1000, 0, 0, 0, 0xe0, 0xc0);
        self->f6cc++;
        self->f6f4 = 1;

        Gfx_SetSubBg3Offset(0, 4);
        G2x_SetBlendAlpha_((volatile u32 *)&REG_BLDCNT_SUB, 8, 0x13, 0, 0x10);
        REG_BG0CNT_SUB = (REG_BG0CNT_SUB & ~3) | 2;
        REG_BG1CNT_SUB = (REG_BG1CNT_SUB & ~3) | 1;
        REG_BG3CNT_SUB &= ~3;
        REG_DISPCNT_SUB = (REG_DISPCNT_SUB & ~0x1f00) | 0x1b00;
        break;
    }
    case 0x78: {
        void *p = AppHeap_AllocObj(0x860);
        if (p) {
            p = DocDialog_Create(p, g_AppMode, 5, 2, 5, 1, 0, 1, 0);
        }
        self->f6e8 = p;
        DocDialog_Init(self->f6e8);

        MenuBg_LoadHeaderBelt((void *)Gfx_LoadSubBg0Scr, 0, (void *)GXS_LoadBG0Char, 0, 0, 2, (void *)GXS_LoadBGPltt, g_AppMode, 0);
        FileLoader_LoadWithCallback(data_020cf3ac, (void *)GXS_LoadBG1Char, 0, 0, 0);
        FileLoader_LoadWithCallback(data_020cf3c8, (void *)Gfx_LoadSubBg1Scr, 0, 0, 0);
        FileLoader_LoadWithCallback(data_020cf3e4, (void *)GXS_LoadBG2Char, 0, 0, 0);
        FileLoader_LoadWithCallback(data_020cf400, (void *)Gfx_LoadSubBg2Scr, 0, 0, 0);
        FileLoader_LoadWithCallback(data_020cf41c, (void *)GXS_LoadBGPltt, 0, 0, 0xa0);
        FileLoader_LoadWithCallback(Locale_FormatAssetPath(data_020cf438, -1), (void *)GXS_LoadOBJ, 0, 0x6000, 0x1000);
        FileLoader_LoadWithCallback(data_020cf458, (void *)GXS_LoadOBJPltt, 0, 0, 0);

        SpriteGroup_Init(self);
        SpriteGroup_LoadSlot(self, 1, 1, data_020cf474, data_020cf490);
        SpriteGroup_SetSlotCharOffset(self, 1, 1, 0x300);

        self->f70c = self->f6cc;
        TouchBtnMgr_AddButton(self->f290, self->f6cc++, 0, 0xe0, 0x80, 0x20, 0x40);
        self->f708 = self->f6cc;
        {
            s32 *p = &self->f6cc;
            TouchBtnMgr_AddButton(self->f290, (*p)++, 0, 0xe0, 8, 0x20, 0x40);
        }

        REG_BG0CNT_SUB = (REG_BG0CNT_SUB & ~3) | 2;
        REG_BG1CNT_SUB = (REG_BG1CNT_SUB & ~3) | 1;
        REG_BG2CNT_SUB &= ~3;
        REG_DISPCNT_SUB = (REG_DISPCNT_SUB & ~0x1f00) | 0x1100;
        break;
    }
    case 14:
    case 15: {
        s32 fake_flag = 0;
        void *p;

        self->f728 = -1;
        self->f6f8 = 1;
        self->f720 = Rng_Next(2);

        if (g_AppMode == APP_MODE_DAILY_TRAINING && g_PlayMode == PLAY_MODE_BRAIN_AGE_CHECK) {
            self->f724 = BrainAgeCheck_GetAverageScore();
            if (SaveSystem_HasPlayedGameToday(g_ActiveSaveSlot, 9) == 0) {
                fake_flag = 1;
            }
        } else {
            switch (g_LastGameSceneId) {
            case 0x11:
                self->f724 = BrainAgeCheck_ScoreCalc20(g_LastResultRankValue);
                break;
            case 0x2a:
                self->f724 = BrainAgeCheck_ScoreWordMemory(g_LastResultRankValue);
                break;
            case 0x1d:
                self->f724 = BrainAgeCheck_ScoreStroop(g_LastResultRankValue);
                break;
            case 0x1c:
                self->f724 = BrainAgeCheck_ScoreStroop(g_LastResultRankValue * 5 / 2);
                break;
            case 0x27:
                self->f724 = BrainAgeCheck_ScoreSpeedCount(g_LastResultRankValue);
                break;
            case 0x28:
            case 0x29:
                self->f724 = BrainAgeCheck_ScoreConnectMaze(g_LastResultRankValue);
                break;
            case 0x31:
                self->f724 = BrainAgeCheck_ScoreNumberCrunch(g_LastResultRankValue);
                break;
            }
        }

        if (g_AppMode == APP_MODE_DAILY_TRAINING) {
            SaveSystem_RecordGameScore(g_ActiveSaveSlot, 9, (u16)self->f724, 1, 0);
        }

        if (g_AppMode == APP_MODE_DAILY_TRAINING && g_PlayMode == PLAY_MODE_BRAIN_AGE_CHECK) {
            s32 days = SaveSystem_CountPlayedDaysForGame(9);
            if (days > 1 && (days % 10) == 0 && SaveSystem_HasFutureDateRecord() == 0 && fake_flag != 0) {
                s32 base = (self->f724 < 50) ? 70 : 20;
                self->f728 = base + Rng_Next(9) + 1;
            }
        }

        if (self->fea0 == 14) {
            if (g_PlayMode == PLAY_MODE_FIRST_CHECK) {
                p = AppHeap_AllocObj(0x860);
                if (p) {
                    p = DocDialog_Create(p, g_AppMode, 0x4e, 3, 2, 1, 0, 1, 0);
                }
                self->f6e8 = p;
            } else {
                p = AppHeap_AllocObj(0x860);
                if (p) {
                    p = DocDialog_Create(p, g_AppMode, 0x4e, 2, 6, 1, 0, 1, 0);
                }
                self->f6e8 = p;
            }
        } else {
            p = AppHeap_AllocObj(0x860);
            if (p) {
                p = DocDialog_Create(p, g_AppMode, 0xd5, 3, 1, 1, 0, 1, 0);
            }
            self->f6e8 = p;
        }
        DocDialog_Init(self->f6e8);

        REG_DISPCNT_SUB &= ~0x00300010;
        MI_DmaFill32(GXi_DmaId, G2S_GetBG3CharPtr(), 0, 0x4000);
        FileLoader_LoadWithCallback(Locale_FormatAssetPath(data_020cf4ac, -1), (void *)GXS_LoadBG3Char, 0, 0, 0);
        FileLoader_LoadWithCallback(Locale_FormatAssetPath(data_020cf4d4, -1), (void *)Gfx_LoadSubBg3Scr, 0, 0, 0);
        FileLoader_LoadWithCallback(data_020cf4fc, (void *)GXS_LoadBGPltt, 0, 0, 0);

        FileLoader_LoadWithCallback(Locale_FormatAssetPath(data_020cf51c, -1), (void *)GXS_LoadOBJ, 0, 0, 0x1000);
        FileLoader_LoadWithCallback(Locale_FormatAssetPath(data_020cf53c, -1), (void *)GXS_LoadOBJ, 0, 0x1000, 0);
        FileLoader_LoadWithCallback(data_020cf560, (void *)GXS_LoadOBJPltt, 0, 0, 0);
        FileLoader_LoadWithCallback(data_020cf57c, (void *)GXS_LoadOBJPltt, 0, 0, 0x20);

        MenuBg_LoadHeaderBelt((void *)Gfx_LoadSubBg0Scr, 0, (void *)GXS_LoadBG0Char, 0, 0, 1, (void *)GXS_LoadBGPltt, g_AppMode, 0);
        {
            s32 val = self->f728 == -1 ? self->f724 : self->f728;
            KawashimaScene_LoadBrainAgeDigits(self, val, self->fea0 == 15 ? 1 : 0);
        }

        SpriteGroup_Init(self);
        SpriteGroup_LoadSlot(self, 1, 0, data_020cf598, data_020cf5b8);
        SpriteGroup_SetSlotCharOffset(self, 1, 0, 0x80);
        SpriteGroup_LoadSlot(self, 1, 1, data_020cf5d8, data_020cf5f4);
        SpriteGroup_LoadSlot(self, 1, 2, data_020cf610, data_020cf62c);
        SpriteGroup_SetSlotCharOffset(self, 1, 2, 0x80);

        self->f70c = self->f6cc;
        TouchBtnMgr_AddButton(self->f290, self->f6cc++, 0, 0xe0, 0x80, 0x20, 0x40);
        REG_DISPCNT_SUB = (REG_DISPCNT_SUB & ~0x1f00) | 0x1100;
        break;
    }
    }

    {
        SaveTime time_end;
        self->f6d8 = 0;
        self->f6d0 = 0;
        self->f788 = 1;
        self->f6dc = 0;
        self->f790 = 0;
        RTC_GetTime(&time_end);
        self->f784 = time_end.second + (time_end.hour + time_end.minute);
    }
    {
        s32 back = self->f70c;
        self->f6a4 = 0xcf3;
        self->f6a0 = back;
    }

    switch (self->fea0) {
    case 3:
        if (NNS_SndPlayerCountPlayingSeqBySeqNo(0) == 0 && NNS_SndPlayerCountPlayingSeqBySeqNo(1) == 0) {
            Audio_PlaySeq(0);
        }
        break;
    case 4:
    case 8:
        if (NNS_SndPlayerCountPlayingSeqBySeqNo(0) == 0 && NNS_SndPlayerCountPlayingSeqBySeqNo(1) == 0) {
            Audio_PlaySeq(1);
        }
        break;
    case 0x5c:
        if (NNS_SndPlayerCountPlayingSeqBySeqNo(3) == 0) {
            Audio_PlaySeq(3);
        }
        break;
    case 0x5d:
        if (NNS_SndPlayerCountPlayingSeqBySeqNo(3) == 0) {
            Audio_PlaySeq(3);
        }
        break;
    case 0x41:
        if (g_AppMode == APP_MODE_DAILY_TRAINING && g_PlayMode == PLAY_MODE_BRAIN_AGE_CHECK && g_BrainAgeCheckStep >= 1 && NNS_SndPlayerCountPlayingSeqBySeqNo(2) == 0) {
            Audio_PlaySeq(2);
        }
        break;
    case 0x66:
        if (g_AppMode == APP_MODE_DAILY_TRAINING) {
            switch (g_PlayMode) {
            case PLAY_MODE_FIRST_CHECK:
                if (NNS_SndPlayerCountPlayingSeqBySeqNo(3) == 0) {
                    Audio_PlaySeq(3);
                }
                break;
            case PLAY_MODE_BRAIN_AGE_CHECK:
                if (NNS_SndPlayerCountPlayingSeqBySeqNo(2) == 0) {
                    Audio_PlaySeq(2);
                }
                break;
            }
        } else if (g_AppMode == APP_MODE_QUICK_PLAY) {
            if (NNS_SndPlayerCountPlayingSeqBySeqNo(1) == 0) {
                Audio_PlaySeq(1);
            }
        }
        break;
    case 0x65:
    case 0x6a:
    case 0x82:
        if (NNS_SndPlayerCountPlayingSeqBySeqNo(2) == 0) {
            Audio_PlaySeq(2);
        }
        break;
    case 11:
        if (NNS_SndPlayerCountPlayingSeqBySeqNo(5) == 0) {
            Audio_PlaySeq(5);
        }
        break;
    }
}