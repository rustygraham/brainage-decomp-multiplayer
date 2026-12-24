#include "game/save_system.h"
#include "game/drawing_quiz.h"
#include "game/engine.h"
#include "game/ui_framework.h"
typedef signed char s8;
typedef unsigned char u8;
typedef signed short s16;
typedef unsigned short u16;
typedef signed int s32;
typedef unsigned int u32;
typedef volatile u32 vu32;

typedef struct {
    ProfileMetaBlock *data;
} SaveSlotPtr;


extern void DrawingGallery_RenderSprites(DrawingGalleryScene *s);

extern SaveSlotPtr *g_ProfileMetaSaves[];

void DrawingGallery_Update(DrawingGalleryScene *s) {
    s32 btn;

    btn = TouchBtnMgr_Update(&s->btnMgr);
    DrawingGallery_RenderSprites(s);

    switch (s->state) {
        case 0:
            if (s->subTimer == 0) {
                if (g_FadeMode == 0) {
                    g_FadeMode = g_FadeNextMode;
                    g_FadeDirection = 1;
                    g_FadeScreenMask = 3;
                    g_FadeDuration = 0x10;
                    g_FadeTimer = 0;
                }
            } else {
                switch (g_FadeMode == 0) {
                    case 0:
                        break;
                    default:
                        s->state++;
                        s->subTimer = -1;
                        s->field_6bc = 0;
                        s->field_6c0 = 0;
                        break;
                }
            }
            break;

        case 1:
            if (TouchBtnMgr_IsHeld(&s->btnMgr) != 0 && btn == 0) {
                s->field_6ec = 1;
                TouchBtnMgr_AddButton(&s->btnMgr, 2, 0, 0xe0, 0x80, 0x20, 0x40);
            }
            if (TouchBtnMgr_IsTriggered(&s->btnMgr) != 0) {
                s->selBtn = btn;
                s->field_6e8 = 1;
                s->state++;
                s->subTimer = -1;
                s->field_6bc = 0;
                s->field_6c0 = 0;
                switch (g_CurSceneId) {
                    case 0x5f:
                        s->nextScene = 0x60;
                        break;
                    case 0x60:
                        s->nextScene = 0x61;
                        break;
                    case 0x61:
                        s->nextScene = 0x62;
                        g_ProfileMetaSaves[s->slotIdx]->data->drawQuizPhase = 0;
                        SaveSystem_FlushSlotMeta(s->slotIdx);
                        break;
                }
                Audio_PlaySfx(0x13);
            }
            break;

        case 2:
            if (s->subTimer > 0xf) {
                s->state++;
                s->subTimer = -1;
                s->field_6bc = 0;
                s->field_6c0 = 0;
            }
            break;

        case 3:
            if (s->subTimer == 0) {
                if (g_FadeMode == 0) {
                    g_FadeMode = 3;
                    g_FadeDirection = 0;
                    g_FadeScreenMask = 3;
                    g_FadeDuration = 0x10;
                    g_FadeTimer = 0;
                }
            } else {
                switch (g_FadeMode == 0) {
                    case 0:
                        break;
                    default:
                        g_NextSceneId = s->nextScene;
                        break;
                }
            }
            break;
    }

    s->subTimer++;
}
