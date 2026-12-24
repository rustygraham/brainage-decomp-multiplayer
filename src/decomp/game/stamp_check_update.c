#include "game/save_system.h"
#include "game/scene_ids.h"
#include "game/engine.h"
#include "game/ui_framework.h"
typedef unsigned char u8;
typedef signed char s8;
typedef unsigned short u16;
typedef short s16;
typedef unsigned int u32;
typedef int s32;

typedef struct {
    s32 flag_00;
    s32 pad04;
    s16 dx_08;
    s16 dy_0a;
} DayEntry;

typedef struct {
    u8 pad0[0x290];
    u8 cal_290[0x1c];
    s32 f2ac;
    u8 pad2b0[0x2f4];
    DayEntry days_5a4[20];
    u8 pad694[0x84];
    u8 btn_718[0x420];
    s32 has_stamp_b38;
    s32 padb3c;
    s16 stamp_x_b40;
    s16 stamp_y_b42;
    s16 state_b44;
    s16 timer_b46;
    u32 year_b48;
    u32 month_b4c;
    u32 day_b50;
    u32 dow_b54;
    u32 year8_b58;
    u32 month8_b5c;
    u32 day8_b60;
    u32 dow8_b64;
    u32 max_day_b68;
} Scene31EBC;

extern u16 g_PrevUnlockFlags;
extern const SaveDate g_CurrentDate;
extern SaveDataBuf *g_ProfileMetaSaves[];

extern void Calendar_UpdateAndRender(void *cal, int a1, int a2);
extern void StampCheck_RenderSprites(Scene31EBC *s);
extern void StampCheck_RecordDailyStamp(Scene31EBC *s);

void StampCheck_ResetDateState(Scene31EBC *s) {
    SaveDate d;
    s->state_b44 = 0;
    s->timer_b46 = 0;
    d = g_CurrentDate;
    s->year_b48 = d.year;
    s->month_b4c = d.month;
    s->day_b50 = d.day;
    s->dow_b54 = d.week;
    s->year8_b58 = (u8)s->year_b48;
    s->month8_b5c = (u8)s->month_b4c;
    s->day8_b60 = (u8)s->day_b50;
    s->dow8_b64 = (u8)s->dow_b54;
}

void StampCheck_Update(Scene31EBC *s) {
    TouchBtnMgr_Update(s->btn_718);
    switch (s->state_b44) {
    case 0:
        if (s->timer_b46++ == 0) {
            if (g_FadeMode == 0) {
                g_FadeMode = g_FadeNextMode;
                g_FadeDirection = 1;
                g_FadeScreenMask = 3;
                g_FadeDuration = 0x10;
                g_FadeTimer = 0;
            }
        } else if ((g_FadeMode ? 0 : 1) != 0) {
            s->state_b44 = 1;
            s->timer_b46 = 0;
        }
        break;
    case 1:
        if (TouchBtnMgr_IsTriggered(s->btn_718) != 0) {
            s->state_b44 = 2;
            if (s->days_5a4[s->day_b50 - 1].flag_00 == 0) {
                s32 dx = g_TouchState.x - 0x70;
                s32 dy = g_TouchState.y - 0x60;
                if (dx < -16) dx = -16;
                if (dx > 16) dx = 16;
                if (dy < -16) dy = -16;
                if (dy > 16) dy = 16;
                s->has_stamp_b38 = 1;
                s->stamp_x_b40 = (s16)dx;
                s->stamp_y_b42 = (s16)dy;
                Audio_PlaySfx(0x12);
                StampCheck_RecordDailyStamp(s);
            }
        }
        s->days_5a4[s->day_b50 - 1].flag_00 = s->has_stamp_b38;
        s->days_5a4[s->day_b50 - 1].dx_08 = (s16)(s->stamp_x_b40 / 4);
        s->days_5a4[s->day_b50 - 1].dy_0a = (s16)(s->stamp_y_b42 / 4);
        break;
    case 2:
        if (s->timer_b46++ > 60) {
            s->state_b44 = 3;
            s->timer_b46 = 0;
        }
        break;
    case 3:
        if (s->timer_b46++ == 0) {
            if (g_FadeMode == 0) {
                g_FadeMode = 3;
                g_FadeDirection = 0;
                g_FadeScreenMask = 3;
                g_FadeDuration = 0x10;
                g_FadeTimer = 0;
            }
        } else if ((g_FadeMode ? 0 : 1) != 0) {
            if ((*(u16 *)(g_ProfileMetaSaves[g_ActiveSaveSlot]->buf + 0x14) - g_PrevUnlockFlags) != 0) {
                g_NextSceneId = SCENE_UNLOCK_ANNOUNCE;
                return;
            } else {
                Audio_StopBgm(40);
                g_NextSceneId = SCENE_GAME_SELECT;
                return;
            }
        }
        break;
    }
    StampCheck_RenderSprites(s);
    Calendar_UpdateAndRender(s->cal_290, 0, 0);
}
