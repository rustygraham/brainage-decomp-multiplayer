#include "game/records_graph.h"
#include "game/ui_framework.h"
#include "game/save_system.h"
#include "sdk/hw_regs.h"
typedef unsigned char u8;
typedef unsigned short u16;
typedef unsigned int u32;
typedef int s32;

extern SaveDataBuf *g_ProfileHeaderSaves[4];
extern void *g_AppMode;
extern s32 g_FadeMode;
extern s32 g_FadeNextMode;
extern s32 g_FadeDirection;
extern s32 g_FadeScreenMask;
extern s32 g_FadeDuration;
extern s32 g_FadeTimer;
extern s32 g_NextSceneId;
extern s32 g_LastGameSceneId;
extern u8 g_CalendarSelectedYear;
extern u8 g_CalendarSelectedMonth;

extern void RecordGraph_RenderSprites(void *g);
extern void *Audio_PlaySfx(s32 argument);
extern void RecordGraphScene_ToggleCompareMode(RecordGraphScene *s);
extern void Gfx_ResetDisplayMode(s32 a0);
extern void Fade_SetBlank(s32 a0);
extern s32 GameId_FromSceneId(s32 scene);
extern void MenuBg_LoadHeaderBelt(void (*a0)(void), s32 a1, void (*a2)(void), s32 a3, s32 a4, s32 a5, void (*a6)(void), void *a7, s32 a8);
extern void RecordGraph_Setup(void *s, s32 mode, s32 kind, s32 yr_arg, s32 mo_arg);
extern void GXS_LoadBGPltt(void);
extern void Gfx_LoadSubBg3Scr(void);
extern void GXS_LoadBG3Char(void);

void RecordGraphScene_InitScene(RecordGraphScene *s) {
    s32 count;
    s32 i;
    u32 ym;

    Gfx_ResetDisplayMode(3);
    Fade_SetBlank(0);
    REG_DISPCNT &= 0xffcfffefU;
    REG_DISPCNT_SUB &= 0xffcfffefU;

    s->state = 0;
    s->timer = 0;
    s->field_6bc = 0;
    s->field_6c0 = 0;
    s->sel = -1;
    s->field_6b0 = 0;
    s->field_6d8 = 0;
    s->compareMode = 0;
    s->field_6cc = g_ActiveSaveSlot;
    s->field_6d0 = GameId_FromSceneId(g_LastGameSceneId);

    count = 0;
    for (i = 0; i < 4; i++) {
        if (g_ProfileHeaderSaves[i]->buf[7] != 0) {
            count++;
        }
    }

    if (count > 1) {
        s->field_6d8 = 1;
        MenuBg_LoadHeaderBelt(Gfx_LoadSubBg3Scr, 0, GXS_LoadBG3Char, 0, 0, 2, GXS_LoadBGPltt, g_AppMode, 0);
    } else {
        MenuBg_LoadHeaderBelt(Gfx_LoadSubBg3Scr, 0, GXS_LoadBG3Char, 0, 0, 0, GXS_LoadBGPltt, g_AppMode, 0);
    }

    ym = (g_CalendarSelectedYear << 8) | g_CalendarSelectedMonth;
    RecordGraph_Setup(s->graph, 1, s->field_6d0, (u8)(ym >> 8), (u8)ym);

    TouchBtnMgr_Reset(s->btnMgr);
    TouchBtnMgr_AddButton(s->btnMgr, 0, 0, 0xe0, 0, 0x20, 0x40);
    if (s->field_6d8 != 0) {
        TouchBtnMgr_AddButton(s->btnMgr, 1, 0, 0xe0, 0x48, 0x20, 0x78);
    }

    REG_DISPCNT = (REG_DISPCNT & ~0x1f00U) | 0x1f00U;
    REG_DISPCNT_SUB = (REG_DISPCNT_SUB & ~0x1f00U) | 0x1f00U;
}

void RecordGraphScene_Update(RecordGraphScene *s) {
    s32 btn = TouchBtnMgr_Update(s->btnMgr);
    RecordGraph_RenderSprites(s->graph);

    switch (s->state) {
    case 0:
        if (s->timer == 0) {
            if (g_FadeMode == 0) {
                g_FadeMode = g_FadeNextMode;
                g_FadeDirection = 1;
                g_FadeScreenMask = 3;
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
        if (TouchBtnMgr_IsTriggered(s->btnMgr) != 0) {
            if (btn == 0) {
                s->sel = btn;
                s->graph->field_6c4 = s->sel;
                s->state++;
                s->timer = -1;
                s->field_6bc = 0;
                s->field_6c0 = 0;
                s->nextScene = 0x32;
                Audio_PlaySfx(0);
            } else if (btn == 1) {
                if (s->compareMode != 0) {
                    s->sel = -1;
                    Audio_PlaySfx(0x3d);
                } else {
                    s->sel = btn;
                    Audio_PlaySfx(0x1c);
                }
                s->graph->field_6c4 = s->sel;
                s->state = 4;
            }
        }
        break;
    case 2:
        if (s->timer > 15) {
            s->state++;
            s->timer = -1;
            s->field_6bc = 0;
            s->field_6c0 = 0;
        }
        break;
    case 3:
        if (s->timer == 0) {
            if (g_FadeMode == 0) {
                g_FadeMode = 3;
                g_FadeDirection = 0;
                g_FadeScreenMask = 3;
                g_FadeDuration = 0x10;
                g_FadeTimer = 0;
            }
        } else {
            switch (g_FadeMode == 0) {
            default:
                g_NextSceneId = s->nextScene;
                break;
            case 0:
                break;
            }
        }
        break;
    case 4:
        RecordGraphScene_ToggleCompareMode(s);
        s->state = 1;
        break;
    }

    s->timer++;
}
