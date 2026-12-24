#include "sdk/nnsys.h"
#include "game/ui_framework.h"
#include "game/engine.h"
#include "sdk/nitro.h"
typedef unsigned char u8;
typedef unsigned short u16;
typedef unsigned int u32;
typedef int s32;

typedef struct {
    u8 pad0[0x708];
    s32 ready;
} SubObj708;

typedef struct {
    u8 pad0[0x250];
    void *obj_250;
    s32 pad254;
    s32 pos_x;
    s32 pos_y;
    u8 pad260[8];
    s32 field_268;
    u8 pad26c[0x14];
    s32 field_280;
    u8 pad284[0x430];
    s32 state_6b4;
    u8 pad6b8[8];
    s32 sel_6c0;
    s32 sel_6c4;
    s32 pad6c8;
    SubObj708 *sub_6cc;
    u8 pad6d0[8];
    s32 flag_6d8;
    s32 pad6dc;
    s32 flag_6e0;
    s32 flag_6e4;
    s32 flag_6e8;
} WhUiScene;

extern u16 g_WbtTargetAidBitmap;
extern s32 g_WbtBlockInfoIdx;
extern s32 g_WbtDstBufSize;
extern s32 g_WbtClientStartedFlag;
extern s32 g_WbtClientState;
extern s32 g_WbtRetryCount;
extern s32 g_WbtDstBuf;
extern s32 g_WbtTransferStarted;
extern s32 g_WbtLoopCounter;
extern u8 g_WbtUserDataBuf[];
extern void *g_WbtBlockInfoTable[16];
extern void *g_WbtRecvDataBufs[16];
extern void *g_WbtPacketBitmaps[16];

extern void WBT_CancelCurrentCommand(u16 mask);
extern void WBT_PutUserData(u16 port, const void *buf, u32 sz, void *cb);
extern void WBT_RequestSync(u16 port, void *cb);
extern u8 SaveSystem_IsAsyncSaveBusy(void);
extern void WbtClient_Callback(void);

static inline s32 is_ready_708(SubObj708 *o) {
    return (o->ready == 1) ? 1 : 0;
}

void WbtClient_SendAck(void) {
    MI_CpuFill8(g_WbtUserDataBuf, 0, 9);
    g_WbtUserDataBuf[0] = 0xfa;
    WBT_PutUserData(g_WbtTargetAidBitmap, g_WbtUserDataBuf, 9, (void *)WbtClient_Callback);
}

void WbtClient_StopDownload(void) {
    s32 i;
    g_WbtTransferStarted = 0;
    g_WbtClientState = 0;
    g_WbtDstBuf = 0;
    WBT_CancelCurrentCommand(0xffff);
    for (i = 0; i < 16; i++) {
        if (g_WbtBlockInfoTable[i] != 0) {
            AppHeap_Free(g_WbtBlockInfoTable[i]);
            g_WbtBlockInfoTable[i] = 0;
        }
        if (g_WbtRecvDataBufs[i] != 0) {
            AppHeap_Free(g_WbtRecvDataBufs[i]);
            g_WbtRecvDataBufs[i] = 0;
        }
        if (g_WbtPacketBitmaps[i] != 0) {
            AppHeap_Free(g_WbtPacketBitmaps[i]);
            g_WbtPacketBitmaps[i] = 0;
        }
    }
}

void WbtClient_StartDownload(s32 a0, s32 a1) {
    s32 irq = OS_DisableInterrupts();
    s32 i;
    if (g_WbtTransferStarted != 0) {
        OS_RestoreInterrupts(irq);
        return;
    }
    g_WbtTransferStarted = 1;
    if (g_WbtClientStartedFlag == 0) {
        g_WbtClientStartedFlag = 1;
        for (i = 0; i < 16; i++) {
            g_WbtBlockInfoTable[i] = 0;
            g_WbtRecvDataBufs[i] = 0;
            g_WbtPacketBitmaps[i] = 0;
        }
    }
    for (i = 0; i < 16; i++) {
        if (g_WbtBlockInfoTable[i] != 0) {
            AppHeap_Free(g_WbtBlockInfoTable[i]);
            g_WbtBlockInfoTable[i] = 0;
        }
        if (g_WbtRecvDataBufs[i] != 0) {
            AppHeap_Free(g_WbtRecvDataBufs[i]);
            g_WbtRecvDataBufs[i] = 0;
        }
        if (g_WbtPacketBitmaps[i] != 0) {
            AppHeap_Free(g_WbtPacketBitmaps[i]);
            g_WbtPacketBitmaps[i] = 0;
        }
    }
    OS_RestoreInterrupts(irq);
    WBT_RequestSync(g_WbtTargetAidBitmap, (void *)WbtClient_Callback);
    g_WbtDstBuf = a0;
    g_WbtDstBufSize = a1;
    g_WbtClientState = 0;
    g_WbtRetryCount = 0;
    g_WbtLoopCounter = 0;
    g_WbtBlockInfoIdx = 0;
}
