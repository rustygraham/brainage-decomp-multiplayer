#include "sdk/nitro.h"
#include "game/engine.h"
typedef unsigned char u8;
typedef unsigned short u16;
typedef short s16;
typedef unsigned int u32;
typedef int s32;

typedef struct {
    u8 pad0[0x10];
    u16 maxEntry;
    u8 pad12[0x22];
    u16 parentMaxSize;
    u16 childMaxSize;
} WMParentParam;

typedef struct {
    u32 f00;
    s32 f04;
    u16 f08;
    u16 f0a;
    u16 f0c;
    s16 f0e;
    u32 f10;
    s16 f14;
} DsCallback;

typedef struct {
    u32 f00;
    s32 f04;
} DsInfoHdr;

typedef struct {
    u8 pad0[0x20];
    s32 field_20;
} WhCtx20;

extern u16 g_WbtTargetAidBitmap;
extern WhCtx20 *g_WhCommCtx;
extern u16 g_WcFramePeriod;
extern u16 g_WcAid;
extern s32 g_WcScanDlpStationMode;
extern void *g_WcDsRecvBuf;
extern void *g_WcDsInfo;
extern s32 g_WcSsidCheckEnabled;
extern s32 g_WcRecvBufSize;
extern void *g_WcSendBuf;
extern s32 g_WcSendBufSize;
extern void *g_WcBssDesc;
extern void *g_WcScanParam;
extern void *g_WcParentParam;
extern void *g_WcWmSysBuf;
extern void *g_WcMpRecvCallback;
extern void *g_WcEventCallback;
extern WMParentParam *g_WcUserParentParam;
extern s32 g_WcMpSendReady;
extern s32 g_WcInitParam;
extern s32 g_WcUseDataSharing;
extern void *g_WcRecvBuf;
extern void *g_WcSsidBuf;
extern s32 g_WcStatus;
extern s32 g_WbtBlockInfoIdx;
extern s32 g_WbtDstBufSize;
extern s32 g_WbtTotalBlockCount;
extern s32 g_WbtClientState;
extern s32 g_WbtRetryCount;
extern void *g_WbtDstBuf;
extern s32 g_WbtTransferStarted;
extern s32 g_WbtLoopCounter;
extern DsInfoHdr *g_WbtBlockInfoTable[16];
extern void *g_WbtRecvDataBufs[16];
extern void *g_WbtPacketBitmaps[16];

extern s32 WM_Init(void *wmSysBuf, u16 dmaNo);
extern s32 WBT_GetBlock(u16 aidBitmap, u32 a1, const void *src1, u32 a3, const void *src2, void *callback);
extern s32 WBT_GetBlockInfo(u16 aidBitmap, u32 a1, const void *src1, void *callback);
extern s32 WBT_CalcPacketbitmapSize(s32 size);
extern s32 WBT_AidbitmapToAid(s32 bitmap);
extern void WhComm_SetDisconnectFlag(s32 a0);
extern void Wc_FreeBuffers(void);
extern void WbtClient_SendAck(void);

void WbtClient_Callback(DsCallback *cb) {
    s32 idx = WBT_AidbitmapToAid(cb->f0a);
    switch (cb->f04) {
    case 0:
    case 1:
    case 2:
        break;
    case 3:
        if (g_WbtClientState != 0) {
            return;
        }
        g_WbtBlockInfoIdx = 0;
        g_WbtTotalBlockCount = cb->f14;
        if (g_WbtTotalBlockCount > 1) {
            g_WbtClientState = 2;
            g_WhCommCtx->field_20 = 1;
            WhComm_SetDisconnectFlag(1);
            return;
        }
        if (g_WbtBlockInfoTable[idx] == 0) {
            g_WbtBlockInfoTable[idx] = (DsInfoHdr *)AppHeap_Alloc(0x28, 0x20);
        }
        if (cb->f08 == 0) {
            WBT_GetBlockInfo(g_WbtTargetAidBitmap, g_WbtBlockInfoIdx, g_WbtBlockInfoTable, WbtClient_Callback);
        }
        break;
    case 11:
        if (cb->f0e == 0 ||
            (cb->f0e != 0 && cb->f0e != 1 && cb->f0e != 2 && cb->f0e != 3 && cb->f0e != 4 && cb->f0e != 5 && cb->f0e != 6)) {
            g_WbtTransferStarted = 0;
            g_WbtClientState = 1;
            return;
        }
        if (g_WbtRetryCount >= 3) {
            g_WbtClientState = 2;
            g_WhCommCtx->field_20 = 1;
            WhComm_SetDisconnectFlag(1);
            return;
        }
        WbtClient_SendAck();
        g_WbtRetryCount++;
        break;
    case 4:
        break;
    case 7:
        if (g_WbtRecvDataBufs[idx] != 0) {
            AppHeap_Free(g_WbtRecvDataBufs[idx]);
        }
        g_WbtRecvDataBufs[idx] = AppHeap_Alloc(g_WbtBlockInfoTable[idx]->f04, 0x20);
        if (g_WbtPacketBitmaps[idx] != 0) {
            AppHeap_Free(g_WbtPacketBitmaps[idx]);
        }
        g_WbtPacketBitmaps[idx] = AppHeap_Alloc(WBT_CalcPacketbitmapSize(g_WbtBlockInfoTable[idx]->f04), 0x20);
        if (cb->f08 == 0) {
            WBT_GetBlock(g_WbtTargetAidBitmap, g_WbtBlockInfoTable[idx]->f00, g_WbtRecvDataBufs, g_WbtBlockInfoTable[idx]->f04, g_WbtPacketBitmaps, WbtClient_Callback);
        }
        break;
    case 6:
        break;
    case 5:
        if (g_WbtDstBuf != 0) {
            s32 sz = Math_MinInt(g_WbtDstBufSize, g_WbtBlockInfoTable[idx]->f04);
            MIi_CpuCopy32(g_WbtRecvDataBufs[idx], g_WbtDstBuf, sz);
            DC_FlushRange(g_WbtDstBuf, sz);
        }
        if (g_WbtRecvDataBufs[idx] != 0) {
            AppHeap_Free(g_WbtRecvDataBufs[idx]);
        }
        g_WbtRecvDataBufs[idx] = 0;
        if (g_WbtPacketBitmaps[idx] != 0) {
            AppHeap_Free(g_WbtPacketBitmaps[idx]);
        }
        g_WbtPacketBitmaps[idx] = 0;
        if (g_WbtBlockInfoTable[idx] != 0) {
            AppHeap_Free(g_WbtBlockInfoTable[idx]);
        }
        g_WbtBlockInfoTable[idx] = 0;
        g_WbtBlockInfoTable[idx] = (DsInfoHdr *)AppHeap_Alloc(0x28, 0x20);
        if (cb->f08 == 0) {
            g_WbtBlockInfoIdx++;
            if (g_WbtBlockInfoIdx < g_WbtTotalBlockCount) {
                g_WbtClientState = 2;
                g_WhCommCtx->field_20 = 1;
                WhComm_SetDisconnectFlag(1);
            } else {
                g_WbtBlockInfoIdx = 0;
                if (++g_WbtLoopCounter > 99999) {
                    g_WbtLoopCounter = 0;
                }
                g_WbtRetryCount = 0;
                WbtClient_SendAck();
                g_WbtRetryCount++;
            }
        }
        break;
    case 8:
    case 9:
    case 10:
    case 12:
    case 13:
    case 14:
    case 15:
    case 16:
        break;
    }
}

s32 WbtClient_GetStatus(void) {
    return g_WbtClientState;
}

s32 Wc_Init(WMParentParam *param, s32 a1, s32 a2, u16 a3) {
    s32 s1;
    s32 s2;
    s32 r1;
    s32 r2;

    g_WcStatus = 0;
    g_WcAid = 0;
    g_WcFramePeriod = a3;
    g_WcUseDataSharing = a1;
    g_WcInitParam = a2;
    g_WcUserParentParam = param;
    if (a1 == 0) {
        g_WcMpSendReady = 0;
    }
    g_WcMpRecvCallback = 0;
    g_WcEventCallback = 0;
    if (g_WcWmSysBuf == 0) {
        g_WcWmSysBuf = AppHeap_Alloc(0x1700, 0x20);
    }
    if (g_WcParentParam == 0) {
        g_WcParentParam = AppHeap_Alloc(0x40, 0x20);
    }
    if (g_WcScanParam == 0) {
        g_WcScanParam = AppHeap_Alloc(0x20, 0x20);
    }
    if (g_WcBssDesc == 0) {
        g_WcBssDesc = AppHeap_Alloc(0xc0, 0x20);
    }
    if (g_WcUseDataSharing != 0) {
        if (g_WcDsInfo == 0) {
            g_WcDsInfo = AppHeap_Alloc(0x820, 0x20);
        }
        if (g_WcDsRecvBuf == 0) {
            g_WcDsRecvBuf = AppHeap_Alloc(0x200, 0x20);
        }
    }
    g_WcScanDlpStationMode = 0;
    g_WcSsidCheckEnabled = 0;
    s1 = (param->parentMaxSize + 0x23) & ~0x1f;
    s2 = (param->childMaxSize + 0x21) & ~0x1f;
    g_WcSendBufSize = (s1 > s2) ? s1 : s2;
    if (g_WcSendBuf == 0) {
        g_WcSendBuf = AppHeap_Alloc(g_WcSendBufSize, 0x20);
    }
    r1 = (((param->childMaxSize + 0xe) * param->maxEntry + 0x29) & ~0x1f) << 1;
    r2 = ((param->parentMaxSize + 0x55) & ~0x1f) << 1;
    g_WcRecvBufSize = (r1 > r2) ? r1 : r2;
    if (g_WcRecvBuf == 0) {
        g_WcRecvBuf = AppHeap_Alloc(g_WcRecvBufSize, 0x20);
    }
    if (g_WcSsidBuf == 0) {
        g_WcSsidBuf = AppHeap_Alloc(0x18, 0x20);
    }
    {
        s32 err = WM_Init(g_WcWmSysBuf, 2);
        if (err != 0 && err != 2) {
            Wc_FreeBuffers();
            return 0;
        }
    }
    return 1;
}
