#include "sdk/nitro.h"
#include "game/recognition.h"
#include "game/engine.h"
typedef unsigned char u8;
typedef unsigned short u16;
typedef short s16;
typedef unsigned int u32;
typedef int s32;

extern const char data_020cc598[];
extern void *g_HwrMsgQueue;
extern MicRec *g_MicRecInstance;

extern void OS_JoinThread(void *th);
extern void OS_CreateThread(void *th, void (*fn)(void *), void *arg, void *stackTop, u32 stackSize, u32 prio);
extern int OS_JamMessage(void *q, void *msg, s32 flags);
extern void OS_InitMessageQueue(void *q, void *buf, s32 cap);
extern void Hwr_WorkerThreadMain(void *arg);
extern void HwrMgr_ClearSlot(HwrMgr *m, s32 idx);
extern MicRec *MicRec_GetInstance(void);
extern void MicRec_AsrCallback(s32 ev, s16 *param);
extern s32 MicRec_Start(MicRec *r, s32 target);
extern void *FileLoader_LoadFileAlloc(const char *path, s32 align);
extern void Asr_StopRecognition(void);
extern int Asr_StartRecognition(void *a0, s16 a1, void *a2, void *a3, void (*cb)(s32, s16 *));
extern u32 Decuma_GetSessionSize(void);
extern int Decuma_EndSession(void *p);
extern u32 Decuma_GetIsolatedWorkSize(void);

s32 MicRec_Start(MicRec *r, s32 target) {
    s32 started = 0;
    if (r->disabled != 0) {
        return 0;
    }
    if (!r->running) {
        r->cbDone = 0;
        r->cbEvent = 0;
        PM_SetAmpGain(2);
        Asr_StartRecognition(r->grammar, r->f2e, r->param, r->res, MicRec_AsrCallback);
        r->running = 1;
        started = 1;
    }
    r->target = target;
    return started;
}

s32 MicRec_Stop(MicRec *r) {
    s32 ret = 0;
    if (r->disabled != 0) {
        return 0;
    }
    if (r->running) {
        r->running = 0;
        Asr_StopRecognition();
        while (r->cbDone == 0) {
        }
        ret = 1;
    }
    return ret;
}

void MicRec_AsrCallback(s32 ev, s16 *param) {
    if (MicRec_GetInstance() == 0) {
        return;
    }
    MicRec_GetInstance()->cbEvent = (s16)ev;
    switch (ev) {
    case 0:
        break;
    case 1:
        MicRec_GetInstance()->cbParam = *param;
        break;
    case 2:
    case 3:
        MicRec_GetInstance()->cbParam = *param;
        break;
    case 4:
        break;
    }
    MicRec_GetInstance()->cbDone = 1;
}

MicRec *MicRec_GetInstance(void) {
    return g_MicRecInstance;
}

HwrMgr *HwrMgr_Create(HwrMgr *m, s32 max_slots) {
    s32 i;
    m->slots = (HwrSlot *)AppHeap_AllocArray((u32)(max_slots * 0x370));
    m->dict = FileLoader_LoadFileAlloc(data_020cc598, 0x10);
    m->maxSlots = max_slots;
    for (i = 0; i < max_slots; i++) {
        HwrSlot *s = &m->slots[i];
        s->recogCtx = AppHeap_Alloc(Decuma_GetSessionSize(), 4);
        s->sub0 = (HwrSub0 *)AppHeap_AllocObj(0x10);
        MI_CpuFill8(s->sub0, 0, 0x10);
        *(void **)s->sub0 = m->dict;
        s->sub2 = (HwrSub2 *)AppHeap_AllocObj(0x30);
        MI_CpuFill8(s->sub2, 0, 0x30);
        *((void **)s->sub2 + 9) = m->dict;
        s->buf204 = AppHeap_Alloc(Decuma_GetIsolatedWorkSize(), 4);
        s->ptsBuf208 = (HwrPoint16 *)AppHeap_AllocArray(0x4000);
        s->strokes20c = (HwrStroke *)AppHeap_AllocArray(0x100);
        s->buf1fc = AppHeap_AllocArray(0x4000);
        s->buf200 = AppHeap_AllocArray(0x100);
    }
    g_HwrMsgQueue = AppHeap_AllocObj(0x14);
    OS_InitMessageQueue(g_HwrMsgQueue, m->msgBuf, 0x10);
    m->threadStack = (u8 *)AppHeap_Alloc(0x4000, 0);
    OS_CreateThread(m->thread, Hwr_WorkerThreadMain, 0, m->threadStack + 0x4000, 0x4000, 0x14);
    OS_WakeupThreadDirect(m->thread);
    return m;
}

HwrMgr *HwrMgr_Destroy(HwrMgr *m) {
    s32 i;
    if (!OS_IsThreadTerminated(m->thread)) {
        OS_JamMessage(g_HwrMsgQueue, 0, 1);
        OS_JoinThread(m->thread);
    }
    AppHeap_Free(m->threadStack);
    m->threadStack = 0;
    AppHeap_FreeObj(g_HwrMsgQueue);
    g_HwrMsgQueue = 0;
    for (i = 0; i < m->maxSlots; i++) {
        HwrSlot *s = &m->slots[i];
        AppHeap_FreeArray(s->buf200);
        AppHeap_FreeArray(s->buf1fc);
        AppHeap_FreeArray(s->strokes20c);
        AppHeap_FreeArray(s->ptsBuf208);
        AppHeap_FreeObj(s->sub2);
        AppHeap_FreeObj(s->sub0);
        AppHeap_Free(s->buf204);
        if (s->active && s->inited) {
            Decuma_EndSession(s->recogCtx);
        }
        AppHeap_Free(s->recogCtx);
    }
    AppHeap_Free(m->dict);
    AppHeap_FreeArray(m->slots);
    m->slots = 0;
    return m;
}
