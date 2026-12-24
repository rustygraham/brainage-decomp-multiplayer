#include "sdk/nitro.h"
#include "game/wireless.h"
#include "game/engine.h"
typedef unsigned char u8;
typedef unsigned short u16;
typedef unsigned int u32;
typedef int BOOL;


typedef struct {
    u16 apiid;
    u16 errcode;
    u16 state;
    u16 pad6;
    u32 pad8;
    void *data;
    u16 length;
    u16 aid;
} WMPortRecvCallback;

extern u16 g_WcFramePeriod;
extern void *g_WcDsRecvBuf;
extern void *g_WcDsInfo;
extern int g_WcSsidCheckEnabled;
extern int g_WcRecvBufSize;
extern void *g_WcSendBuf;
extern int g_WcSendBufSize;
extern void *g_WcBssDesc;
extern void *g_WcScanParam;
extern WmParentParam *g_WcParentParam;
extern void *g_WcWmSysBuf;
extern void (*g_WcMpRecvCallback)(u16 aid, void *data, u16 len);
extern void (*g_WcEventCallback)(void *arg);
extern WmParentParam *g_WcUserParentParam;
extern int g_WcMpSendReady;
extern int g_WcUseDataSharing;
extern void *g_WcRecvBuf;
extern void *g_WcSsidBuf;
extern int g_WcStatus;

extern int WM_SetPortCallback(u16 port, void *cb, u16 flag);
extern int WM_StartConnectEx(void *cb, void *bssDesc, void *ssid, BOOL powerSave, u16 authMode);
extern int WM_StartScan(void *cb, void *param);
extern int WM_StartParent(void *cb);
extern int WM_Enable(void *cb);
extern int WM_StartMPEx(void *cb, void *recvBuf, u16 recvBufSize, void *sendBuf, u16 sendBufSize, u16 mpFreq, u16 defaultRetryCount, BOOL minPollBmpMode, BOOL singlePacketMode, BOOL fixFreqMode, BOOL ignoreFatalError);
extern int WM_StartDataSharing(void *dsInfo, u16 port, u16 aidBitmap, u16 dataLength, BOOL doubleMode);

extern void Wc_PortReceiveCallback(void *arg);
extern void Wc_SetMpDataCallback(void *arg);
extern void Wc_StartMPCallback(void *arg);
extern void Wc_StartConnectCallback(void *arg);
extern void Wc_EndScanCallback(void *arg);
extern void Wc_StartScanCallback(void *arg);
extern void Wc_StartParentCallback(void *arg);
extern void Wc_SetParentParamCallback(void *arg);
extern void Wc_ResetCallback(void *arg);
extern void Wc_IndicateCallback(void *arg);
extern void Wc_EnableCallback(void *arg);
extern void Wc_PowerOnCallback(void *arg);
extern void Wc_DisableCallback(void *arg);
extern void Wc_EnableCoreCallback(void *arg);

void Wc_SetMpDataCallback(void *arg) {
    g_WcMpSendReady = 1;
    if (g_WcEventCallback != 0) {
        g_WcEventCallback(arg);
    }
}

void Wc_PortReceiveCallback(void *arg) {
    WMPortRecvCallback *cb = (WMPortRecvCallback *)arg;
    if (cb->errcode != 0) {
        return;
    }
    switch (cb->state) {
    case 7:
        break;
    case 0x15:
        switch (g_WcStatus) {
        case 3:
            if (g_WcMpRecvCallback != 0) {
                g_WcMpRecvCallback(cb->aid, cb->data, cb->length);
            }
            break;
        case 4:
            if (g_WcMpRecvCallback != 0) {
                g_WcMpRecvCallback(0, cb->data, cb->length);
            }
            break;
        }
        break;
    case 9:
        switch (g_WcStatus) {
        case 3:
            if (g_WcMpRecvCallback != 0) {
                g_WcMpRecvCallback(cb->aid, 0, 0);
            }
            break;
        case 4:
            if (g_WcMpRecvCallback != 0) {
                g_WcMpRecvCallback(0, 0, 0);
            }
            break;
        }
        break;
    }
}

BOOL Wc_Enable(void) {
    if (WM_Enable((void *)Wc_EnableCoreCallback) != 2) {
        g_WcStatus = 1;
        return 0;
    }
    return 1;
}

BOOL Wc_Disable(void) {
    if (WM_Disable((void *)Wc_DisableCallback) != 2) {
        g_WcStatus = 1;
        return 0;
    }
    return 1;
}

BOOL Wc_PowerOn(void) {
    if (WM_PowerOn((void *)Wc_PowerOnCallback) != 2) {
        g_WcStatus = 1;
        return 0;
    }
    return 1;
}

BOOL Wc_PowerOff(void) {
    if (WM_PowerOff((void *)Wc_EnableCallback) != 2) {
        g_WcStatus = 1;
        return 0;
    }
    return 1;
}

BOOL Wc_SetIndCallback(void) {
    if (WM_SetIndCallback((void *)Wc_IndicateCallback) != 0) {
        g_WcStatus = 1;
        return 0;
    }
    return 1;
}

BOOL Wc_Reset(void) {
    if (g_WcStatus != 2 && g_WcStatus != 1) {
        g_WcStatus = 2;
    }
    if (WM_Reset((void *)Wc_ResetCallback) != 2) {
        g_WcStatus = 1;
        return 0;
    }
    return 1;
}

BOOL Wc_SetParentParam(void) {
    return WM_SetParentParameter((void *)Wc_SetParentParamCallback, g_WcParentParam) == 2;
}

BOOL Wc_StartParentCore(void) {
    return WM_StartParent((void *)Wc_StartParentCallback) == 2;
}

BOOL Wc_StartScan(void) {
    return WM_StartScan((void *)Wc_StartScanCallback, g_WcScanParam) == 2;
}

BOOL Wc_EndScan(void) {
    return WM_EndScan((void *)Wc_EndScanCallback) == 2;
}

BOOL Wc_StartConnect(void) {
    if (WM_StartConnectEx((void *)Wc_StartConnectCallback, g_WcBssDesc, (g_WcSsidCheckEnabled != 0) ? g_WcSsidBuf : 0, 1, 0) != 2) {
        return 0;
    }
    return 1;
}

BOOL Wc_StartMP(void) {
    if (g_WcUseDataSharing == 0) {
        if (WM_SetPortCallback(4, (void *)Wc_PortReceiveCallback, 0) != 0) {
            return 0;
        }
    }
    if (WM_StartMPEx((void *)Wc_StartMPCallback, g_WcRecvBuf, (u16)g_WcRecvBufSize, g_WcSendBuf, (u16)g_WcSendBufSize, (u16)((g_WcParentParam->csFlag == 0) ? 1 : 0), 0, 0, 0, 0, 0) != 2) {
        return 0;
    }
    return 1;
}

BOOL Wc_StartDataSharing(void) {
    WmParentParam *p = g_WcUserParentParam;
    u16 aidBitmap = (u16)((1 << (p->maxEntry + 1)) - 1);
    if (WM_StartDataSharing(g_WcDsInfo, 0xc, aidBitmap, p->childMaxSize, (g_WcFramePeriod <= 1) ? 1 : 0) != 0) {
        return 0;
    }
    return 1;
}

BOOL Wc_SetMpData(const void *data, u16 size) {
    if (WM_SetMPDataToPortEx((void *)Wc_SetMpDataCallback, 0, data, size, 0xffff, 4, 2) != 2) {
        g_WcMpSendReady = 1;
        return 0;
    }
    return 1;
}

void Wc_FreeBuffers(void) {
    AppHeap_Free(g_WcRecvBuf);
    g_WcRecvBuf = 0;
    AppHeap_Free(g_WcSendBuf);
    g_WcSendBuf = 0;
    if (g_WcUseDataSharing != 0) {
        AppHeap_Free(g_WcDsRecvBuf);
        g_WcDsRecvBuf = 0;
        AppHeap_Free(g_WcDsInfo);
        g_WcDsInfo = 0;
    }
    AppHeap_Free(g_WcBssDesc);
    g_WcBssDesc = 0;
    AppHeap_Free(g_WcScanParam);
    g_WcScanParam = 0;
    AppHeap_Free(g_WcParentParam);
    g_WcParentParam = 0;
    AppHeap_Free(g_WcWmSysBuf);
    g_WcWmSysBuf = 0;
    AppHeap_Free(g_WcSsidBuf);
    g_WcSsidBuf = 0;
}
