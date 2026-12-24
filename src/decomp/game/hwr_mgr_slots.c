#include "game/recognition.h"
typedef unsigned char u8;
typedef unsigned short u16;
typedef unsigned int u32;
typedef int s32;

extern void *g_HwrMsgQueue;

extern s32 OS_SendMessage(void *q, void *msg, s32 flags);
extern void HwrMgr_ClearSlot(HwrMgr *m, s32 idx);
extern int Decuma_BeginSession(void *a0, HwrSub0 *a1, HwrFilter f);

s32 HwrMgr_AddSlot(HwrMgr *m, s32 kind, s32 x, s32 y, s32 w, s32 h, s32 topY, s32 botY) {
    s32 i;
    s32 ret = -1;
    for (i = 0; i < m->maxSlots; i++) {
        HwrSlot *s = &m->slots[i];
        if (!s->active) {
            HwrFilter f;
            s->active = 1;
            s->slotIdx = i;
            s->seq++;
            s->kind = kind;
            switch (s->kind) {
            case 0:
            case 2:
                f.flags = 0x10;
                break;
            case 1:
                f.flags = 0x30c;
                break;
            }
            f.mode = 1;
            s->minX = x;
            s->minY = y;
            s->maxX = w;
            s->maxY = h;
            s->expectedAns = -1;
            s->dictCnt = 0;
            s->subMode = 0;
            switch (s->kind) {
            case 2:
                s->sub2->f2c = 0;
                s->sub2->f1c = 0xff - topY;
                s->sub2->f20 = 0xff - botY;
                {
                    HwrFilter *dst = &s->sub2->filter;
                    dst->flags = f.flags;
                    dst->mode = f.mode;
                }
                s->inited = 0;
                break;
            case 0:
            case 1:
                s->sub0->f04 = 0;
                s->sub0->f0c = (u16)(0xff - topY);
                s->sub0->f0e = (u16)(0xff - botY);
                if (!s->inited) {
                    Decuma_BeginSession(s->recogCtx, s->sub0, f);
                    s->inited = 1;
                }
                break;
            }
            HwrMgr_ClearSlot(m, i);
            ret = i;
            break;
        }
    }
    return ret;
}

void HwrMgr_SetExpectedAnswer(HwrMgr *m, s32 idx, s32 mode, s32 f224) {
    HwrSlot *s = &m->slots[idx];
    if (!s->active) {
        return;
    }
    if (s->kind == 0) {
        s->expectedAns = f224;
        s->subMode = mode;
    }
}

void HwrMgr_SetCandidateWordList(HwrMgr *m, s32 idx, const u16 **list, s32 cnt) {
    HwrSlot *s = &m->slots[idx];
    s32 i, j;
    if (!s->active) {
        return;
    }
    if (s->kind != 1) {
        return;
    }
    for (i = 0; i < cnt; i++) {
        for (j = 0; j < 4; j++) {
            s->dict[i][j] = list[i][j];
        }
    }
    s->dictCnt = cnt;
    s->subMode = 3;
}

void HwrMgr_DeactivateSlot(HwrMgr *m, s32 idx) {
    HwrSlot *s = &m->slots[idx];
    if (!s->active) {
        return;
    }
    HwrMgr_ClearSlot(m, idx);
    s->active = 0;
}

void HwrMgr_ClearSlot(HwrMgr *m, s32 idx) {
    HwrSlot *s = &m->slots[idx];
    if (!s->active) {
        return;
    }
    m->curSlot = -1;
    s->seq++;
    s->strokeStart = 0;
    s->ptCnt = 0;
    s->strokeCnt = 0;
    s->res2Idx = 0;
    s->field_220 = 0;
    s->resultVal = -1;
    s->wordA[0] = 0;
    s->delayTimer = 0;
    s->field_368 = -1;
    s->resetReq = 1;
}

void HwrMgr_ClearAllSlots(HwrMgr *m) {
    s32 i;
    for (i = 0; i < m->maxSlots; i++) {
        HwrMgr_ClearSlot(m, i);
    }
}

s32 HwrMgr_EnqueueJob(HwrMgr *m, HwrSlot *slot) {
    s32 ok = 0;
    if ((u32)m->qCount < 16u) {
        HwrJob *j = &m->jobs[m->qTail];
        j->done = 0;
        j->slot = slot;
        j->seq = slot->seq;
        j->startStroke = slot->strokeCnt;
        j->endStroke = slot->strokeCnt + 1;
        if (OS_SendMessage(g_HwrMsgQueue, j, 0) != 0) {
            m->qTail++;
            m->qCount++;
            if (m->qTail >= 16u) {
                m->qTail = 0;
            }
            ok = 1;
        }
    }
    return ok;
}
