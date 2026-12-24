#include "game/scene_ids.h"
#include "game/ui_framework.h"
#include "game/calendar.h"
#include "sdk/nitro.h"
#include "sdk/nnsys.h"
#include "game/engine.h"
#include "game/save_system.h"
#include "game/menus.h"
typedef unsigned char u8;
typedef signed char s8;
typedef unsigned short u16;
typedef signed short s16;
typedef unsigned int u32;
typedef signed int s32;

typedef struct {
    s32 v[2][4];
} Tbl2x4;

typedef struct {
    s32 v[2][4][3];
} Tbl2x4x3;

typedef struct {
    s32 v[4];
} Date4;

extern void Calendar_UpdateAndRender(CalendarObj *s, s32 a1, s32 a2);
extern void BrainAgeCheck_ResetSession(s32 val);
extern void Calendar_ShiftMonth(CalendarObj *cal, s32 delta);
extern u32 SaveSystem_GetEarliestPlayedDate(s32 idx);
extern void Calendar_AllocGlobal(void);
extern void Calendar_Init(CalendarObj *s, s32 screen);
extern void Calendar_LoadStampGraphics(CalendarObj *a0, s32 flag);
extern s32 Calendar_SetMonth(CalendarObj *s, s32 year, s32 month, s32 a3);

extern Tbl2x4 data_020c7530;
extern Tbl2x4 data_020c7510;
extern Tbl2x4x3 data_020c7550;
extern Tbl2x4 data_020c74f0;
extern CalendarObj *g_CalendarGlobal;
extern u16 g_PadHeld;
extern u32 data_020cf648;
extern u32 data_020cf670;
extern u32 data_020cf698;
extern u32 data_020cf6b8;
extern u32 data_020cf6e0;
extern u32 data_020cf728;
extern u32 data_020cf704;
extern u32 data_020cf768;
extern u32 data_020cf74c;
extern u32 data_020cf7ac;
extern u32 data_020cf784;
extern Date4 g_CurrentDate;

static inline void init_screen_mode(s32 mode) {
    Gfx_ResetDisplayMode(mode);
    Fade_SetBlank(mode);
}

static inline void fade_in(s32 c) {
    if (g_FadeMode == 0) {
        g_FadeMode = g_FadeNextMode;
        g_FadeDirection = 1;
        g_FadeScreenMask = c;
        g_FadeDuration = 0x10;
        g_FadeTimer = 0;
    }
}

static inline void fade_start(s32 a, s32 b, s32 c, s32 d, s32 e) {
    if (g_FadeMode == 0) {
        g_FadeMode = a;
        g_FadeDirection = b;
        g_FadeScreenMask = c;
        g_FadeDuration = d;
        g_FadeTimer = e;
    }
}

void HomeMenu_RenderFrame(HomeMenuScene *s);

void HomeMenu_InitScene(HomeMenuScene *s) {
    u32 first_date;
    s32 is_new;
    Date4 d;
    s32 month;

    is_new = (g_CalendarGlobal == 0);
    s->field_6dc = is_new ? 3 : 2;
    init_screen_mode(s->field_6dc);

    MenuBg_LoadHeaderBelt((void *)Gfx_LoadSubBg0Scr, 0, (void *)GXS_LoadBG0Char, 0, 0, 0, (void *)GXS_LoadBGPltt, g_AppMode, 0);

    FileLoader_LoadWithCallback(&data_020cf648, (void *)GXS_LoadOBJ, 0, 0, 0);
    FileLoader_LoadWithCallback(Locale_FormatAssetPath(&data_020cf670, -1), (void *)GXS_LoadOBJ, 0, 0, 0);
    FileLoader_LoadWithCallback(Locale_FormatAssetPath(&data_020cf698, -1), (void *)GXS_LoadOBJ, 0, 0x7000, 0x1000);

    if (g_ProfileDaysPlayed[g_ActiveSaveSlot] >= 0x16e) {
        FileLoader_LoadWithCallback(&data_020cf6b8, (void *)GXS_LoadOBJPltt, 0, 0, 0);
    } else {
        FileLoader_LoadWithCallback(&data_020cf6e0, (void *)GXS_LoadOBJPltt, 0, 0, 0);
    }

    SpriteGroup_Init(s);
    SpriteGroup_LoadSlot(s, 1, 0, &data_020cf704, &data_020cf728);
    SpriteGroup_LoadSlot(s, 1, 1, &data_020cf74c, &data_020cf768);
    SpriteGroup_SetSlotCharOffset(s, 1, 1, 0x380);
    SpriteGroup_LoadSlot(s, 1, 2, &data_020cf784, &data_020cf7ac);

    first_date = SaveSystem_GetEarliestPlayedDate(-1);
    d = g_CurrentDate;
    month = d.v[1];
    if (is_new != 0) {
        Calendar_AllocGlobal();
        Calendar_Init(g_CalendarGlobal, 0);
        g_CalendarGlobal->showStamps = 1;
        Calendar_LoadStampGraphics(g_CalendarGlobal, 0);
        Calendar_SetMonth(g_CalendarGlobal, d.v[0] + 2000, month, 1);
    }

    s->curYear = d.v[0];
    s->curMonth = month;
    if (first_date > (u32)((s->curYear << 16) | (s->curMonth << 8))) {
        s->minYear = s->curYear;
        s->minMonth = s->curMonth;
    } else {
        s->minYear = (first_date >> 16) & 0xff;
        s->minMonth = (first_date >> 8) & 0xff;
    }

    REG_DISPCNT_SUB = (REG_DISPCNT_SUB & ~0x1f00) | 0x1100;

    s->state = 0;
    s->timer = 0;
    s->field_6bc = 0;
    s->field_6c0 = 0;
    s->sel = -1;
    s->field_6b0 = 0;
    s->field_6d0 = 0;
    s->field_6d4 = 0;
    s->field_6d8 = 0;
    s->field_6cc = 1;

    TouchBtnMgr_Reset(&s->btnMgr);
    TouchBtnMgr_AddButton(&s->btnMgr, 0, 0, 0xe0, 8, 0x20, 0x40);
    if (s->field_6cc != 0) {
        TouchBtnMgr_AddButton(&s->btnMgr, 1, 0, 0xac, 8, 0x28, 0xb0);
        TouchBtnMgr_AddButton(&s->btnMgr, 2, 0, 0x78, 8, 0x28, 0xb0);
        TouchBtnMgr_AddButton(&s->btnMgr, 3, 0, 0x44, 8, 0x28, 0xb0);
        TouchBtnMgr_AddButton(&s->btnMgr, 4, 0, 0x10, 8, 0x28, 0xb0);
    } else {
        TouchBtnMgr_AddButton(&s->btnMgr, 2, 0, 0x78, 8, 0x5c, 0xb0);
        TouchBtnMgr_AddButton(&s->btnMgr, 3, 0, 0x44, 8, 0x28, 0xb0);
        TouchBtnMgr_AddButton(&s->btnMgr, 4, 0, 0x10, 8, 0x28, 0xb0);
    }
    TouchBtnMgr_AddButton(&s->btnMgr, 5, 0, 0xe4, 0x5c, 0x18, 0x1e);
    TouchBtnMgr_AddButton(&s->btnMgr, 6, 0, 0xe4, 0x98, 0x18, 0x1e);

    if (g_ProfileDaysPlayed[g_ActiveSaveSlot] >= 0x16e) {
        TouchBtnMgr_RemoveButton(&s->btnMgr, 1);
        TouchBtnMgr_RemoveButton(&s->btnMgr, 2);
    }

    if (NNS_SndPlayerCountPlayingSeqBySeqNo(2) == 0) {
        Audio_PlaySeq(2);
    }
}

void HomeMenu_Update(HomeMenuScene *s) {
    s32 touch;

    touch = TouchBtnMgr_Update(&s->btnMgr);
    HomeMenu_RenderFrame(s);

    switch (s->state) {
    case 0:
        if (s->timer == 0) {
            fade_in(s->field_6dc);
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
        s->field_6c0 = Math_MaxInt(s->field_6c0 - 1, 0);
        if (s->field_6c0 == 0) {
            s->sel = -1;
        }
        if (TouchBtnMgr_IsTriggered(&s->btnMgr) != 0) {
            s->field_6e0 = 3;
            switch (touch) {
            case 0:
                Audio_PlaySfx(0);
                s->nextScene = 0x19;
                s->field_6d4 = 1;
                break;
            case 1:
                Audio_PlaySeq(0x11);
                g_PlayMode = PLAY_MODE_BRAIN_AGE_CHECK;
                if ((g_PadHeld & 4) != 0) {
                    s->nextScene = 0x65;
                    g_LastGameSceneId = SCENE_NONE;
                    BrainAgeCheck_ResetSession(1);
                } else {
                    s->nextScene = 0x65;
                    BrainAgeCheck_ResetSession(0);
                }
                break;
            case 2:
                Audio_PlaySeq(0x11);
                g_PlayMode = PLAY_MODE_TRAINING;
                g_LastGameSceneId = SCENE_NONE;
                s->nextScene = 0x32;
                s->field_6e0 = 2;
                break;
            case 3:
                Audio_PlaySeq(0x11);
                if ((g_PadHeld & 4) != 0) {
                    g_LastGameSceneId = SCENE_NONE;
                    s->nextScene = 0x77;
                } else {
                    g_PlayMode = PLAY_MODE_GRAPH_CHECK;
                    g_LastGameSceneId = SCENE_NONE;
                    s->nextScene = 0x32;
                }
                break;
            case 4:
                Audio_PlaySeq(0x11);
                Audio_StopBgm(0x28);
                g_PlayMode = PLAY_MODE_OPTIONS;
                s->nextScene = 0x49;
                break;
            case 5:
                if (s->minYear != g_CalendarGlobal->viewYear || s->minMonth != g_CalendarGlobal->viewMonth) {
                    s->sel = touch;
                    s->field_6c0 = 0x14;
                    Calendar_ShiftMonth(g_CalendarGlobal, -1);
                    Audio_PlaySfx(0x22);
                }
                s->nextScene = 0;
                break;
            case 6:
                if (s->curYear != g_CalendarGlobal->viewYear || s->curMonth != g_CalendarGlobal->viewMonth) {
                    s->sel = touch;
                    s->field_6c0 = 0x14;
                    Calendar_ShiftMonth(g_CalendarGlobal, 1);
                    Audio_PlaySfx(0x21);
                }
                s->nextScene = 0;
                break;
            }
            if (s->nextScene != 0) {
                s32 i;
                s->sel = touch;
                s->field_6d0 = 1;
                s->state++;
                s->timer = -1;
                s->field_6bc = 0;
                s->field_6c0 = 0;
                for (i = 0; i < 5; i++) {
                    if (i != touch) {
                        TouchBtnMgr_RemoveButton(&s->btnMgr, i);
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
            if (s->field_6d4 != 0) {
                fade_start(4, 0, s->field_6e0, 0x10, 0);
            } else {
                fade_start(3, 0, s->field_6e0, 0x10, 0);
            }
        } else {
            switch (g_FadeMode == 0) {
            case 0:
                break;
            default:
                g_NextSceneId = s->nextScene;
                if (s->nextScene == 0x10) {
                    GXx_SetMasterBrightness_(&REG_MASTER_BRIGHT, 0);
                    GXx_SetMasterBrightness_(&REG_MASTER_BRIGHT_SUB, 0);
                }
                break;
            }
        }
        break;
    }

    if (s->state == 2 || s->state == 3) {
        s->field_6d8 += 8;
    }
    s->timer++;
}

void HomeMenu_RenderFrame(HomeMenuScene *s) {
    Tbl2x4x3 t84;
    Tbl2x4 t24;
    Tbl2x4 t44;
    Tbl2x4 t64;
    s32 sel;
    s32 off;
    s32 i;

    sel = s->sel;
    t24 = data_020c7530;
    t44 = data_020c7510;
    t84 = data_020c7550;
    t64 = data_020c74f0;

    {
        CalendarObj *cal = g_CalendarGlobal;
        s32 yr = cal->viewYear;
        s32 a2 = 1;
        s32 a1;
        if (s->curYear == yr && s->curMonth == cal->viewMonth) {
            a2 = 0;
        }
        a1 = (s->minYear != yr || s->minMonth != cal->viewMonth) ? 1 : 0;
        Calendar_UpdateAndRender(cal, a1, a2);
    }

    SpriteGroup_SelectSprite(s, 1, 1, (s->sel == 0) ? 7 : 6);
    s->renderX = 0x100000;
    s->renderY = 0;
    SpriteGroup_SubmitSprite(s);

    for (i = 0; i < 4; i++) {
        if (t24.v[s->field_6cc][i] != -1) {
            s32 y;
            s32 x;
            y = t64.v[s->field_6cc][i];
            if (i + 1 == sel || sel == 0) {
                off = 0;
            } else {
                off = Math_MaxInt(s->field_6d8 - (3 - i) * 0x20, 0) << 12;
            }
            x = off + 0x60000;
            if (sel == i + 1) {
                s32 idx = ((s->field_6d0 == 0) ? 1 : 0) + t44.v[s->field_6cc][i];
                SpriteGroup_SelectSprite(s, 1, 0, idx);
                s->renderX = y;
                s->renderY = x;
                s->renderZ = 1;
                NNS_G2dSetCellAnimationCurrentFrame(s->renderInst, 0x1000);
                SpriteGroup_SubmitSprite(s);
            } else {
                s32 j;
                for (j = 0; j < t24.v[s->field_6cc][i]; j++) {
                    if (off < t84.v[s->field_6cc][i][j]) {
                        SpriteGroup_SelectSprite(s, 1, 0, j + (t44.v[s->field_6cc][i] - 3));
                        s->renderX = y;
                        s->renderY = x;
                        SpriteGroup_SubmitSprite(s);
                    }
                }
            }
        }
    }

    {
        s32 can_prev = 1;
        if (s->minYear == g_CalendarGlobal->viewYear && s->minMonth == g_CalendarGlobal->viewMonth) {
            can_prev = 0;
        }
        SpriteGroup_SelectSprite(s, 1, 2, (s->sel == 5) ? ((can_prev != 0) ? 0x34 : 0x35) : ((can_prev != 0) ? 0x33 : 0x36));
        s->renderX = 0x80000;
        s->renderY = 0x60000;
        SpriteGroup_SubmitSprite(s);
    }

    {
        s32 can_next = 1;
        if (s->curYear == g_CalendarGlobal->viewYear && s->curMonth == g_CalendarGlobal->viewMonth) {
            can_next = 0;
        }
        SpriteGroup_SelectSprite(s, 1, 2, (s->sel == 6) ? ((can_next != 0) ? 0x38 : 0x39) : ((can_next != 0) ? 0x37 : 0x3a));
        s->renderX = 0x80000;
        s->renderY = 0x60000;
        SpriteGroup_SubmitSprite(s);
    }

    SpriteGroup_SelectSprite(s, 1, 2, 0x3b);
    s->renderX = 0x80000;
    s->renderY = 0x60000;
    SpriteGroup_SubmitSprite(s);

    SpriteGroup_FlushPanel(s, 1);
}