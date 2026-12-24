#include "game/engine.h"
#include "game/minigame_scenes.h"
#include "game/scene_ids.h"
#include "game/ui_framework.h"
typedef unsigned char u8;
typedef unsigned short u16;
typedef unsigned int u32;
typedef int s32;

extern u8 g_TouchTriggered;
extern u16 g_PadHeld;
extern TouchState g_TouchState;

extern void Calendar_FreeGlobal(void);
extern void Canvas_ClearTouchButtons(CanvasState *sub);
extern s32 Canvas_AddTouchButton(CanvasState *sub, s32 x, s32 y, s32 w, s32 h);
extern s32 TouchBtnMgr_FindById(TouchBtnMgr *m, s32 id);
extern void TouchBtnMgr_SyncCanvasRegions(TouchBtnMgr *m);
extern s32 TouchBtnMgr_HitTest(TouchBtnMgr *m, TouchBtn *b);

void TouchBtnMgr_AddButton(void *mgr, s32 id, s32 shape, s32 x, s32 y, s32 w, s32 h) {
    TouchBtnMgr *m = (TouchBtnMgr *)mgr;
    s32 add = 1;
    s32 i;
    for (i = 0; i < 32; i++) {
        if (m->btns[i].active != 0 && shape == m->btns[i].shape && x == m->btns[i].x && y == m->btns[i].y && w == m->btns[i].w && h == m->btns[i].h) {
            add = 0;
            break;
        }
    }
    if (add != 0) {
        for (i = 0; i < 32; i++) {
            if (m->btns[i].active == 0) {
                m->btns[i].id = id;
                m->btns[i].shape = shape;
                m->btns[i].x = x;
                m->btns[i].y = y;
                m->btns[i].w = w;
                m->btns[i].h = h;
                m->btns[i].active = 1;
                TouchBtnMgr_SyncCanvasRegions(m);
                break;
            }
        }
    }
}

void TouchBtnMgr_RemoveButton(void *mgr, s32 id) {
    TouchBtnMgr *m = (TouchBtnMgr *)mgr;
    s32 i;
    for (i = 0; i < 32; i++) {
        if (id == m->btns[i].id && m->btns[i].active != 0) {
            m->btns[i].active = 0;
            TouchBtnMgr_SyncCanvasRegions(m);
        }
    }
}

void TouchBtnMgr_SetPos(TouchBtnMgr *m, s32 id, s32 x, s32 y) {
    s32 i;
    for (i = 0; i < 32; i++) {
        if (id == m->btns[i].id) {
            m->btns[i].x = x;
            m->btns[i].y = y;
        }
    }
}

void TouchBtnMgr_SetSize(TouchBtnMgr *m, s32 id, s32 w, s32 h) {
    s32 i;
    for (i = 0; i < 32; i++) {
        if (id == m->btns[i].id) {
            m->btns[i].w = w;
            m->btns[i].h = h;
        }
    }
}

void TouchBtnMgr_AttachCanvas(void *mgr, void *sub) {
    TouchBtnMgr *m = (TouchBtnMgr *)mgr;
    m->canvas = sub;
    ((CanvasState *)m->canvas)->ownerBtnMgr = m;
    TouchBtnMgr_SyncCanvasRegions(m);
}

void TouchBtnMgr_SyncCanvasRegions(TouchBtnMgr *m) {
    s32 i;
    if (m->canvas == 0) {
        return;
    }
    Canvas_ClearTouchButtons((CanvasState *)m->canvas);
    for (i = 0; i < 32; i++) {
        TouchBtn *b = &m->btns[i];
        b->regionId = -1;
        if (b->active != 0) {
            switch (b->shape) {
            case 0:
                b->regionId = Canvas_AddTouchButton((CanvasState *)m->canvas, b->x, b->y, b->w, b->h);
                break;
            case 1:
                b->regionId = Canvas_AddTouchButton((CanvasState *)m->canvas, b->x - b->w, b->y - b->h, b->w * 2, b->h * 2);
                break;
            }
        }
    }
}

s32 TouchBtnMgr_FindById(TouchBtnMgr *m, s32 id) {
    s32 res = -1;
    s32 i;
    for (i = 0; i < 32; i++) {
        if (m->btns[i].active != 0 && id == m->btns[i].id) {
            res = i;
            break;
        }
    }
    return res;
}

StroopScene *HomeMenu_Create(StroopScene *s) {
    SpriteGroup_Construct(s);
    TouchBtnMgr_Construct((TouchBtnMgr *)s->btnMgr);
    return s;
}

StroopScene *HomeMenu_Destroy(StroopScene *s) {
    SpriteGroup_UnloadSlot(s, 1, 0);
    SpriteGroup_UnloadSlot(s, 1, 1);
    SpriteGroup_UnloadSlot(s, 1, 2);
    if (s->field_6c8 != 0x32 || (s->field_6c8 == 0x32 && (g_PlayMode == PLAY_MODE_GRAPH_CHECK || g_PlayMode == PLAY_MODE_BRAIN_AGE_CHECK || g_PlayMode == PLAY_MODE_GRAPH_TRAINING || g_PlayMode == PLAY_MODE_GRAPH_ALL))) {
        Calendar_FreeGlobal();
    }
    TouchBtnMgr_Destroy((TouchBtnMgr *)s->btnMgr);
    SpriteGroup_Destroy(s);
    return s;
}
