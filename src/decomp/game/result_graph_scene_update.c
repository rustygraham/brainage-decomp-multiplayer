#include "game/scene_ids.h"
#include "game/records_graph.h"
#include "game/ui_framework.h"
#include "game/save_system.h"
typedef unsigned char u8;
typedef unsigned short u16;
typedef unsigned int u32;
typedef signed char s8;
typedef signed short s16;
typedef signed int s32;

typedef struct {
    u8 pad0[0x17];
    u8 f17;
} SaveDataA;


extern void ResultGraph_RenderSprites(void *s);
extern void *Audio_PlaySeq(int argument);

extern s32 g_FadeMode;
extern s32 g_FadeNextMode;
extern s32 g_FadeDirection;
extern s32 g_FadeScreenMask;
extern s32 g_FadeDuration;
extern s32 g_FadeTimer;
extern SaveDataA **g_TodayRecordSaves[];
extern s32 g_PlayMode;
extern s32 g_NextSceneId;

static inline s32 IsFadeDone(void) {
    if (g_FadeMode == 0) {
        return 1;
    }
    return 0;
}

static inline void NextState(ResultGraphScene *s) {
    s->state++;
    s->timer = -1;
    s->field_6bc = 0;
    s->field_6c0 = 0;
}

void ResultGraphScene_Update(ResultGraphScene *s) {
    s32 btn = TouchBtnMgr_Update(s->btnMgr);
    ResultGraph_RenderSprites(s->resultGraph);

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
            if (TouchBtnMgr_IsTriggered(s->btnMgr) && btn == 0) {
                s->sel = btn;
                s->state++;
                s->timer = -1;
                s->field_6bc = 0;
                s->field_6c0 = 0;
                if ((*g_TodayRecordSaves[g_ActiveSaveSlot])->f17 == 0) {
                    if (g_PlayMode == PLAY_MODE_TRAINING) {
                        s->nextScene = 0x30;
                    } else {
                        s->nextScene = 0x18;
                    }
                } else {
                    s->nextScene = 0x18;
                }
                Audio_PlaySeq(0x11);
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
    }

    s->timer++;
}
