#include "sdk/nitro.h"
#include "game/recognition.h"
typedef unsigned char u8;
typedef unsigned short u16;
typedef short s16;
typedef unsigned int u32;
typedef int s32;

extern void *g_HwrMsgQueue;

extern s32 Decuma_AddStrokeAndRecognize(void *s, HwrStroke *strokes, s32 start, u16 *out0, s32 max0, s32 *cnt0, u16 *out1, s32 max1, s32 *cnt1);
extern s32 Decuma_GetCandidateStrokeCount(void *s, s32 mode, s32 idx, s32 *out);
extern s32 Decuma_GetCandidateResult(void *s, s32 mode, s32 idx, u16 *buf, s32 buf_len, s32 *out_len, u16 *out_score);
extern s32 Decuma_GetCandidateStrokeIds(void *s, s32 mode, s32 idx, u32 *out_ids, s32 *out_cnt);
extern s32 Decuma_RecognizeIsolated(HwrStrokeGroup *grp, u16 **out_ch, s32 max_res, void *a3, void *sub2, void *a5);
extern s32 Hwr_ClassifyStrokeGridCell(void *box, s32 count, HwrPoint16 *pts);

void Hwr_ProcessJob(void *msg) {
    HwrJob *job = (HwrJob *)msg;
    HwrSlot *slot;
    s32 cnt0;
    s32 cnt1;
    s32 len0;
    s32 len1;
    HwrStrokeGroup grp;
    HwrStroke single_stroke;
    u32 ids0[10];
    u32 ids1[10];
    u16 buf0[16];
    u16 buf1[16];

    if (job == 0) {
        return;
    }
    slot = job->slot;
        if (slot->seq == job->seq) {
            switch (slot->kind) {
            case 0:
                Decuma_AddStrokeAndRecognize(slot->recogCtx, &slot->strokes20c[job->startStroke], job->startStroke, slot->cand1Prev, 16, &cnt0, slot->cand1A, 16, &cnt1);
                {
                    s32 i;
                    for (i = 0; i < 15 && slot->cand1Prev[i] != 0; i++) {
                        slot->cand0A[slot->res2Idx] = slot->cand1Prev[i];
                        Decuma_GetCandidateStrokeCount(slot->recogCtx, 0, i, &slot->scores0[slot->res2Idx]);
                        Decuma_GetCandidateResult(slot->recogCtx, 0, i, &slot->cand0B[slot->res2Idx], 16 - i, 0, 0);
                        Decuma_GetCandidateStrokeIds(slot->recogCtx, 0, i, ids0, &slot->strokes0[slot->res2Idx]);
                        slot->res2Idx++;
                    }
                }
                slot->cand0A[slot->res2Idx] = 0;
                slot->cand0B[slot->res2Idx] = 0;

                {
                    s32 i;
                    for (i = 0; i < 15 && slot->cand1A[i] != 0; i++) {
                        Decuma_GetCandidateStrokeCount(slot->recogCtx, 1, i, &slot->scores1[i]);
                        Decuma_GetCandidateResult(slot->recogCtx, 1, i, &slot->cand1B[i], 16 - i, 0, 0);
                        Decuma_GetCandidateStrokeIds(slot->recogCtx, 1, i, ids1, &slot->strokes1[i]);
                    }
                }
                break;

            case 1:
                Decuma_AddStrokeAndRecognize(slot->recogCtx, &slot->strokes20c[job->startStroke], job->startStroke, slot->cand1Prev, 16, &cnt0, slot->cand1A, 16, &cnt1);
                {
                    s32 i;
                    for (i = 0; i < 15 && slot->cand1Prev[i] != 0; i++) {
                        slot->cand0A[slot->res2Idx] = slot->cand1Prev[i];
                        slot->res2Idx++;
                    }
                }
                slot->cand0A[slot->res2Idx] = 0;

                {
                    s32 i;
                    for (i = 0; i < cnt0 && slot->field_220 < 15; i++) {
                        s32 j;
                        Decuma_GetCandidateResult(slot->recogCtx, 0, i, buf0, 16, &len0, 0);
                        for (j = 0; j < len0 && slot->field_220 < 15; j++) {
                            slot->cand0B[slot->field_220] = buf0[j];
                            slot->field_220++;
                        }
                    }
                }
                slot->cand0B[slot->field_220] = 0;

                {
                    s32 k = 0;
                    s32 i;
                    for (i = 0; i < cnt1 && k < 15; i++) {
                        s32 j;
                        Decuma_GetCandidateResult(slot->recogCtx, 1, i, buf1, 16, &len1, 0);
                        for (j = 0; j < len1 && k < 15; j++, k++) {
                            slot->cand1B[k] = buf1[j];
                        }
                    }
                    slot->cand1B[k] = 0;
                }
                break;

            case 2:
                grp.strokeCount = job->endStroke;
                grp.strokes = slot->strokes20c;
                Decuma_RecognizeIsolated(&grp, &slot->res2[0].buf, 1, slot->pad_1f4, slot->sub2, slot->buf204);
                if (job->endStroke == 1) {
                    slot->res2Idx = 0;
                    slot->field_368 = Hwr_ClassifyStrokeGridCell(slot, slot->strokes20c[0].count, slot->strokes20c[0].pts);
                } else if (job->endStroke > 1) {
                    s32 digit = *slot->res2[0].buf - '0';
                    s32 score = slot->res2[0].score;
                    s32 total_pts = 0;
                    s32 box_res0;
                    s32 box_res1;

                    {
                        s32 i;
                        for (i = 0; i < job->endStroke - 1; i++) {
                            total_pts += slot->strokes20c[i].count;
                        }
                    }
                    box_res0 = Hwr_ClassifyStrokeGridCell(slot, total_pts, slot->strokes20c[0].pts);
                    box_res1 = Hwr_ClassifyStrokeGridCell(slot, slot->strokes20c[job->endStroke - 1].count, slot->strokes20c[job->endStroke - 1].pts);
                    if (score < 450 && (digit == 5 || digit == 4 || digit == 7)) {
                        if (box_res1 == 9) {
                            slot->field_368 = 9;
                        }
                    } else {
                        HwrStroke *st = &slot->strokes20c[job->endStroke - 1];
                        single_stroke.count = st->count;
                        single_stroke.pts = st->pts;
                        grp.strokes = &single_stroke;
                        grp.strokeCount = 1;
                        Decuma_RecognizeIsolated(&grp, &slot->res2[0].buf, 1, slot->pad_1f4, slot->sub2, slot->buf204);
                        if ((box_res0 == box_res1 || box_res0 == 9) && score < slot->res2[0].score) {
                            *slot->res2[0].buf = (u16)(digit + '0');
                            slot->res2[0].score = score;
                        } else {
                            s32 last_cnt = slot->strokes20c[job->endStroke - 1].count;
                            u32 copy_sz = last_cnt * 4;
                            MI_CpuCopy8(slot->strokes20c[job->endStroke - 1].pts, slot->buf1fc, copy_sz);
                            MI_CpuCopy8(slot->buf1fc, slot->ptsBuf208, copy_sz);
                            slot->strokes20c[0].count = last_cnt;
                            slot->strokes20c[0].pts = slot->ptsBuf208;
                            slot->strokeCnt = 1;
                            slot->field_368 = Hwr_ClassifyStrokeGridCell(slot, slot->strokes20c[0].count, slot->strokes20c[0].pts);
                        }
                    }
                }
                break;
            }
        }
        job->done = 1;
}

void Hwr_WorkerThreadMain(void *arg) {
    (void)arg;
    while (1) {
        void *msg;
        OS_ReceiveMessage(g_HwrMsgQueue, &msg, 1);
        if (msg == 0) {
            return;
        }
        Hwr_ProcessJob(msg);
    }
}
