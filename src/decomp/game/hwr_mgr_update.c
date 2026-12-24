#include "game/engine.h"
#include "game/recognition.h"
#include "sdk/nitro.h"
typedef unsigned char u8;
typedef signed char s8;
typedef unsigned short u16;
typedef short s16;
typedef unsigned int u32;
typedef int s32;

extern TouchState g_TouchState;

extern s32 HwrMgr_EnqueueJob(HwrMgr *m, HwrSlot *slot);
extern s32 Decuma_ClearSession(void *ctx);
extern void HwrMgr_ClearSlot(HwrMgr *m, s32 idx);

void HwrMgr_ResetAll(HwrMgr *m) {
    s32 i;
    s32 j;
    u32 u;

    for (i = 0; i < m->maxSlots; i++) {
        HwrSlot *slot = &m->slots[i];
        slot->active = 1;
        HwrMgr_ClearSlot(m, i);
        slot->active = 0;
        slot->seq = i << 16;
        slot->resetReq = 0;
        slot->inited = 0;
        MI_CpuFill8(&slot->res2[0], 0, sizeof(HwrSubBuf));
        for (j = 0; j < 2; j++) {
            slot->res2[j].buf = slot->res2Buf[j];
            slot->res2[j].cap = 4;
        }
    }

    {
        HwrJob *q = m->jobs;
        for (u = 0; u < 16; u++) {
            q[u].startStroke = -1;
            q[u].done = 0;
        }
    }

    m->prevTouch = 0;
    m->curSlot = -1;
    m->qCount = 0;
    m->qHead = 0;
    m->qTail = 0;
}

s32 HwrMgr_Update(HwrMgr *m, s32 *out_slot, s32 enable) {
    s32 ret = 0;
    s32 has_reset;

    if (enable != 0 && g_TouchState.touch != 0) {
        s32 tx = g_TouchState.x;
        s32 ty = g_TouchState.y;
        if (m->prevTouch == 0) {
            s32 i;
            m->curSlot = -1;
            for (i = 0; i < m->maxSlots; i++) {
                HwrSlot *s = &m->slots[i];
                if (s->active != 0 &&
                    tx >= s->minX && ty >= s->minY &&
                    tx <= s->maxX && ty <= s->maxY) {
                    m->curSlot = i;
                    break;
                }
            }
        }
        if (m->curSlot >= 0) {
            HwrSlot *s = &m->slots[m->curSlot];
            if (s->ptCnt < 0x1000) {
                if (tx < s->minX) {
                    tx = s->minX;
                }
                if (ty < s->minY) {
                    ty = s->minY;
                }
                if (tx > s->maxX) {
                    tx = s->maxX;
                }
                if (ty > s->maxY) {
                    ty = s->maxY;
                }
                s->ptsBuf208[s->ptCnt].x = (s16)ty;
                s->ptsBuf208[s->ptCnt].y = (s16)(0xff - tx);
                s->ptCnt++;
                s->delayTimer = 0;
            } else {
                m->curSlot = -1;
            }
        }
    } else if (m->prevTouch != 0 && m->curSlot >= 0) {
        HwrSlot *s = &m->slots[m->curSlot];
        if (s->strokeStart != s->ptCnt && s->strokeCnt < 32) {
            s->strokes20c[s->strokeCnt].count = s->ptCnt - s->strokeStart;
            s->strokes20c[s->strokeCnt].pts = &s->ptsBuf208[s->strokeStart];
            s->strokeStart = s->ptCnt;
            HwrMgr_EnqueueJob(m, s);
            s->strokeCnt++;
        }
        m->curSlot = -1;
    }

    m->prevTouch = (g_TouchState.touch != 0 && enable != 0) ? 1 : 0;

    has_reset = 0;
    {
        s32 i;
        for (i = 0; i < m->maxSlots; i++) {
            if (m->slots[i].resetReq != 0) {
                has_reset = 1;
                break;
            }
        }
    }

    if (has_reset != 0) {
        if (m->qCount > 0 && m->jobs[m->qHead].done != 0) {
            m->qHead++;
            m->qCount--;
            if (m->qHead >= 16) {
                m->qHead = 0;
            }
        }
        if (m->qCount == 0) {
            s32 i;
            for (i = 0; i < m->maxSlots; i++) {
                HwrSlot *s = &m->slots[i];
                if (s->resetReq != 0) {
                    switch (s->kind) {
                    case 0:
                    case 1:
                        Decuma_ClearSession(s->recogCtx);
                        s->res2Idx = 0;
                        s->field_220 = 0;
                        break;
                    }
                    s->resetReq = 0;
                }
            }
        }
    } else if (m->qCount > 0) {
        HwrJob *qe = &m->jobs[m->qHead];
        if (qe->done != 0) {
            HwrSlot *s = qe->slot;
            if (s->seq == qe->seq) {
                switch (s->kind) {
                case 0: {
                    s32 dig1[16];
                    s32 dig2[16];
                    s32 dig_strokes[16];
                    s32 cnt = 0;
                    s32 swapped = 0;
                    s32 j;

                    for (j = 0; j < 16 && cnt < 16 && s->cand0A[j] != 0; j++) {
                        dig1[cnt] = s->cand0A[j] - '0';
                        dig2[cnt] = s->cand0B[j] - '0';
                        dig_strokes[cnt] = s->strokes0[j];
                        cnt++;
                    }
                    for (j = 0; j < 16 && cnt < 16 && s->cand1A[j] != 0; j++) {
                        dig1[cnt] = s->cand1A[j] - '0';
                        dig2[cnt] = s->cand1B[j] - '0';
                        dig_strokes[cnt] = s->strokes1[j];
                        cnt++;
                    }

                    if (s->subMode == 2 && s->expectedAns >= 0) {
                        if (s->expectedAns < 10) {
                            if (cnt == 1 && dig2[0] == s->expectedAns && dig2[0] != 1) {
                                dig1[0] = dig2[0];
                                swapped = 1;
                            }
                        } else if (cnt == 2) {
                            if (dig2[0] == s->expectedAns / 10 && dig2[0] != 1) {
                                dig1[0] = dig2[0];
                                swapped = 1;
                            }
                            if (dig2[1] == s->expectedAns % 10 && dig2[0] != 1) {
                                dig1[1] = dig2[1];
                                swapped = 1;
                            }
                        }
                    }

                    s->resultVal = 0;
                    for (j = 0; j < cnt; j++) {
                        s->resultVal = s->resultVal * 10 + dig1[j];
                    }
                    if (s->resultVal >= 100 || s->resultVal < 0) {
                        s->resultVal = 0xffff;
                    }
                    s->delayTimer = 1;

                    if (s->subMode == 1 || s->subMode == 2) {
                        if (s->resultVal == s->expectedAns) {
                            s32 ones = s->resultVal % 10;
                            if (ones == 4 || ones == 5) {
                                switch (s->strokeCnt) {
                                case 1:
                                    s->delayTimer = 11;
                                    break;
                                case 2:
                                    if (s->expectedAns >= 10) {
                                        s->delayTimer = 11;
                                    }
                                    break;
                                case 3:
                                    if (swapped == 0 && s->expectedAns >= 10 && dig_strokes[0] == 2) {
                                        s->delayTimer = 11;
                                    }
                                    break;
                                }
                            }
                        } else if (s->resultVal != 0xffff) {
                            s->delayTimer = 41;
                        }
                    }

                    if (s->delayTimer > 1 && s->expectedAns >= 0) {
                        s32 ones = s->expectedAns % 10;
                        if (ones != 4 && ones != 5 && ones != 7 && s->expectedAns >= 10) {
                            s->delayTimer = 1;
                        }
                    }
                    break;
                }
                case 1: {
                    s32 len = 0;
                    s32 j;

                    for (j = 0; len < 15 && s->cand0A[j] != 0; j++, len++) {
                        s->wordA[len] = s->cand0A[j];
                    }
                    {
                        s32 j2;
                        for (j2 = 0; len < 15 && s->cand1A[j2] != 0; j2++, len++) {
                            s->wordA[len] = s->cand1A[j2];
                        }
                    }
                    s->wordA[len] = 0;

                    len = 0;
                    {
                        s32 j3;
                        for (j3 = 0; len < 15 && s->cand0B[j3] != 0; j3++, len++) {
                            s->wordB[len] = s->cand0B[j3];
                        }
                    }
                    {
                        s32 j4;
                        for (j4 = 0; len < 15 && s->cand1B[j4] != 0; j4++, len++) {
                            s->wordB[len] = s->cand1B[j4];
                        }
                    }
                    s->wordB[len] = 0;
                    s->delayTimer = 1;

                    if (len >= 5) {
                        for (j = 0; j < len; j++) {
                            u16 c0 = s->wordA[j];
                            u16 c1 = s->wordA[j + 1];
                            if ((c0 == 'l' && c1 == 'x') ||
                                (c0 == 'x' && c1 == 'l') ||
                                (c0 == 'l' && c1 == 'r') ||
                                (c0 == 'r' && c1 == 'l')) {
                                s32 k;
                                s->wordA[j] = 'k';
                                for (k = j + 1; k < len; k++) {
                                    s->wordA[k] = s->wordA[k + 1];
                                }
                                len--;
                            }
                        }
                    }

                    if (s->subMode == 3 && len >= 4) {
                        u16 cands[4][8];
                        s32 cand_cnt[4];
                        s32 d;

                        for (j = 0; j < 4; j++) {
                            cands[j][0] = s->wordA[j];
                            cands[j][1] = s->wordB[j];
                            cand_cnt[j] = 2;
                            switch (cands[j][0]) {
                            case 'o':
                                cands[j][2] = 'b';
                                cands[j][3] = 'g';
                                cand_cnt[j] = 4;
                                break;
                            case 'a':
                                cands[j][2] = 'd';
                                cands[j][3] = 'g';
                                cand_cnt[j] = 4;
                                break;
                            case 'n':
                                cands[j][2] = 'h';
                                cand_cnt[j] = 3;
                                break;
                            case 'j':
                                cands[j][2] = 'i';
                                cand_cnt[j] = 3;
                                break;
                            case 'e':
                                cands[j][2] = 'p';
                                cand_cnt[j] = 3;
                                break;
                            case 'w':
                                cands[j][2] = 'k';
                                cands[j][3] = 'n';
                                cand_cnt[j] = 4;
                                break;
                            case 'c':
                                cands[j][2] = 'g';
                                cands[j][3] = 'l';
                                cand_cnt[j] = 4;
                                break;
                            case 'r':
                            case 'x':
                            case 'z':
                                cands[j][2] = 't';
                                cand_cnt[j] = 3;
                                break;
                            }
                        }

                        for (d = 0; d < s->dictCnt; d++) {
                            s32 pos;
                            for (pos = 0; pos < 4; pos++) {
                                s32 found = 0;
                                s32 k;
                                for (k = 0; k < cand_cnt[pos]; k++) {
                                    if (cands[pos][k] == s->dict[d][pos]) {
                                        found = 1;
                                        break;
                                    }
                                }
                                if (found == 0) {
                                    break;
                                }
                            }
                            if (pos == 4) {
                                for (j = 0; j < 4; j++) {
                                    s->wordA[j] = s->dict[d][j];
                                }
                                break;
                            }
                        }
                    }
                    break;
                }
                case 2:
                    if (s->res2[s->res2Idx].score < 500) {
                        s->resultVal = s->res2[s->res2Idx].buf[0] - '0';
                        s->delayTimer = 1;
                    }
                    break;
                }
            }
            m->qHead++;
            m->qCount--;
            if (m->qHead >= 16) {
                m->qHead = 0;
            }
        }
    }

    {
        s32 i;
        for (i = 0; i < m->maxSlots; i++) {
            HwrSlot *s = &m->slots[i];
            if (s->delayTimer > 0) {
                s->delayTimer--;
                if (s->delayTimer == 0) {
                    ret = 1;
                    *out_slot = s->slotIdx;
                    break;
                }
            }
        }
    }

    return ret;
}
