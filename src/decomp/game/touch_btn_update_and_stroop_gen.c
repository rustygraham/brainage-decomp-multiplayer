#include "game/engine.h"
#include "game/minigame_scenes.h"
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

void Stroop_GenerateQuestions(StroopScene *s) {
    switch (s->mode) {
    case 0: {
        s32 i;
        for (i = 0; i < 5; i++) {
            do {
                s->questions[i].color = Rng_Next(4);
                s->questions[i].word = Rng_Next(4);
            } while (i > 0 && s->questions[i - 1].color == s->questions[i].color);
        }
        break;
    }
    case 1: {
        s32 prevWord = s->questions[0].color;
        s32 prevPos = s->curPos;
        s->okPos = prevPos;
        do {
            s->questions[0].color = Rng_Next(4);
            s->questions[0].word = Rng_Next(4);
        } while (prevWord == s->questions[0].color);
        do {
            s->curPos = Rng_Next(6);
        } while (prevPos == s->curPos);
        break;
    }
    }
}

void TouchBtnMgr_Construct(void *mgr) {
    (void)mgr;
}

void TouchBtnMgr_Destroy(void *mgr) {
    (void)mgr;
}

void TouchBtnMgr_Reset(void *mgr) {
    TouchBtnMgr *m = (TouchBtnMgr *)mgr;
    s32 i;
    for (i = 0; i < 32; i++) {
        m->btns[i].regionId = -1;
        m->btns[i].active = 0;
    }
    m->prevId = -1;
    m->curId = -1;
    m->canvas = 0;
    m->keyId = -1;
    m->keyMask = 0;
    m->keyEnabled = 0;
}

s32 TouchBtnMgr_Update(void *mgr) {
    TouchBtnMgr *m = (TouchBtnMgr *)mgr;
    m->prevId = m->curId;
    m->curId = -1;
    if (g_TouchState.touch != 0) {
        s32 i;
        for (i = 0; i < 32; i++) {
            if (m->btns[i].active != 0 && TouchBtnMgr_HitTest(m, &m->btns[i]) != 0) {
                m->curId = m->btns[i].id;
                return m->btns[i].id;
            }
        }
    }
    if (m->keyEnabled != 0 && m->keyId != -1 && (m->keyMask & g_PadHeld) != 0) {
        m->curId = m->keyId;
        return m->keyId;
    }
    return -1;
}

s32 TouchBtnMgr_IsTriggered(void *mgr) {
    TouchBtnMgr *m = (TouchBtnMgr *)mgr;
    if (m->keyEnabled != 0 && m->keyId != -1 && (m->keyMask & g_PadTriggered) != 0) {
        return 1;
    }
    {
        s32 res = 0;
        if (m->curId != -1) {
            s32 ok = 1;
            if (g_TouchTriggered == 0) {
                s32 sub_ok = 0;
                if (m->canvas != 0 && TouchBtnMgr_FindById(m, m->curId) != -1) {
                    s32 rid = m->btns[TouchBtnMgr_FindById(m, m->curId)].regionId;
                    CanvasState *sub = (CanvasState *)m->canvas;
                    if (((rid >= 0) ? sub->btnTrig[rid] : 0) != 0) {
                        sub_ok = 1;
                    }
                }
                if (sub_ok == 0) {
                    ok = 0;
                }
            }
            if (ok != 0) {
                res = 1;
            }
        }
        return res;
    }
}

s32 TouchBtnMgr_IsHeld(void *mgr) {
    TouchBtnMgr *m = (TouchBtnMgr *)mgr;
    if (m->keyEnabled != 0 && m->keyId != -1 && (m->keyMask & g_PadHeld) != 0) {
        return 1;
    }
    {
        s32 res = 0;
        if (m->curId != -1) {
            s32 ok = 1;
            if (g_TouchState.touch == 0) {
                s32 sub_ok = 0;
                if (m->canvas != 0 && TouchBtnMgr_FindById(m, m->curId) != -1) {
                    s32 rid = m->btns[TouchBtnMgr_FindById(m, m->curId)].regionId;
                    CanvasState *sub = (CanvasState *)m->canvas;
                    if (((rid >= 0) ? sub->btnHeld[rid] : 0) != 0) {
                        sub_ok = 1;
                    }
                }
                if (sub_ok == 0) {
                    ok = 0;
                }
            }
            if (ok != 0) {
                res = 1;
            }
        }
        return res;
    }
}

s32 TouchBtnMgr_IsJustEntered(TouchBtnMgr *m) {
    if (g_TouchState.touch != 0 && m->curId != -1 && m->curId != m->prevId) {
        return 1;
    }
    return 0;
}
