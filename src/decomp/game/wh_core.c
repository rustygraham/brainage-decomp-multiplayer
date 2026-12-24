#include "sdk/nitro.h"
#include "game/wireless.h"
typedef unsigned char u8;
typedef unsigned short u16;
typedef unsigned int u32;
typedef short s16;
typedef int s32;
typedef int BOOL;

typedef struct {
    u16 apiid;
    u16 errcode;
    u16 state;
    u16 pad6;
    u16 channel;
    u16 ccaBusyRatio;
    void *data;
    u16 length;
    u16 aid;
    u8 pad14[0xc];
    void (*callback)(BOOL);
} WMCallback;


extern u16 g_WhConnectBitmap;
extern u16 g_WhMeasureChannelBitmap;
extern u16 g_WhAutoConnectFlag;
extern u16 g_WhChannelBusyRatio;
extern u16 g_WhSelectedChannel;
extern u16 g_WhMinBusyRatio;
extern void *g_WhJudgeAcceptFunc;
extern int g_WhConnectMode;
extern int g_WhErrCode;
extern u32 g_WhRandState;
extern u16 (*g_WhChildWepCallback)(void *key, void *bssDesc);
extern int g_WhRecvBufSize;
extern int g_WhSysState;
extern u32 g_WhSendBufSize;
extern void (*g_WhReceiverCallback)(u16 aid, u16 *data, u16 length);
extern u8 g_WhWepKeyBuf[];
extern WmParentParam g_WhParentParam;
extern u8 g_WhKeyShareBuf[];
extern u8 g_WhBssDescBuf[];
extern u8 g_WhSendBuf[];
extern u8 g_WhDsDataSet[];
extern u8 g_WhRecvBuf[];
extern u8 g_WhDsInfo[];
extern u8 g_WhWmSysBuf[];

extern int WM_GetAID(void);
extern int WM_SetPortCallback(u16 port, void *cb, u16 flag);
extern int WM_StartConnectEx(void *cb, void *bssDesc, void *ssid, BOOL powerSave, u16 authMode);
extern int WM_StartMPEx(void *cb, void *recvBuf, u16 recvBufSize, void *sendBuf, u16 sendBufSize, u16 mpFreq, u16 defaultRetryCount, BOOL minPollBmpMode, BOOL singlePacketMode, BOOL fixFreqMode, BOOL ignoreFatalError);
extern int WM_StepDataSharing(void *dsInfo, void *sendData, void *recvData);
extern int WM_StartDataSharing(void *dsInfo, u16 port, u16 aidBitmap, u16 dataLength, BOOL doubleMode);
extern int WM_EndKeySharing(void *cb);
extern int WM_StartKeySharing(void *cb, void *buf);
extern int WM_MeasureChannel(void *cb, u16 ccaMode, u16 edThreshold, u16 channel, u16 measureTime);

extern void WH_Finalize(void);
extern void WH_Reset(void);
extern BOOL WH_StateInInitialize(void);
extern void WH_IndicateHandler(void *arg);
extern void WH_StateInInitializeCallback(void *arg);
extern s16 WH_SelectChannelFromBitmap(u16 bitmap);
extern int WH_MeasureChannelOnce(void *cb, u16 ch);
extern void WH_StateOutMeasureChannel(void *arg);
extern u16 WH_StateInMeasureChannel(u16 ch);
extern void WH_StateOutEnd(void *arg);
extern void WH_PortReceiveCallback(void *arg);
extern void WH_StateOutSetMPData(void *arg);
extern BOOL WH_StateInSetMPData(const void *data, u16 size, void *cb);
extern void WH_StateOutReset(void *arg);
extern BOOL WH_StateInReset(void);
extern void WH_StateOutEndChild(void *arg);
extern BOOL WH_StateInEndChild(void);
extern void WH_StateOutEndChildMP(void *arg);
extern BOOL WH_StateInEndChildMP(void);
extern BOOL WH_StateInEndChildKeyShare(void);
extern void WH_StateOutStartChildKeyShare(void *arg);
extern BOOL WH_StateInStartChildKeyShare(void);
extern void WH_StateOutStartChildMP(void *arg);
extern BOOL WH_StateInStartChildMP(void);
extern void WH_StateOutStartChild(void *arg);
extern BOOL WH_StateInStartChild(void);
extern void WH_StateOutSetChildWEPKey(void *arg);
extern BOOL WH_StateInSetChildWEPKey(void);
extern void WH_StateOutEndScan(void *arg);
extern BOOL WH_StateInEndParentMP(void);
extern void WH_StateOutEndParentKeyShare(void *arg);
extern BOOL WH_StateInEndParentKeyShare(void);
extern BOOL WH_StateInSetParentParam(void);
extern void WH_SetError(int err);
extern void WH_ChangeSysState(int state);

BOOL WH_EndScan(void) {
    if (g_WhSysState != 2) {
        return 0;
    }
    WH_ChangeSysState(3);
    return 1;
}

BOOL WH_StateInEndScan(void) {
    int err = WM_EndScan((void *)WH_StateOutEndScan);
    if (err != 2) {
        WH_SetError(err);
        return 0;
    }
    return 1;
}

void WH_StateOutEndScan(void *arg) {
    WMCallback *cb = (WMCallback *)arg;
    if (cb->errcode != 0) {
        WH_SetError(cb->errcode);
        return;
    }
    WH_ChangeSysState(1);
    if (g_WhAutoConnectFlag == 0) {
        return;
    }
    if (g_WhChildWepCallback != 0) {
        if (!WH_StateInSetChildWEPKey()) {
            WH_ChangeSysState(9);
        }
    } else {
        if (!WH_StateInStartChild()) {
            WH_ChangeSysState(9);
        }
    }
}

BOOL WH_StateInSetChildWEPKey(void) {
    u16 wepmode;
    int err;
    WH_ChangeSysState(3);
    wepmode = g_WhChildWepCallback(g_WhWepKeyBuf, g_WhBssDescBuf);
    err = WM_SetWEPKey((void *)WH_StateOutSetChildWEPKey, wepmode, g_WhWepKeyBuf);
    if (err != 2) {
        WH_SetError(err);
        WH_ChangeSysState(9);
        return 0;
    }
    return 1;
}

void WH_StateOutSetChildWEPKey(void *arg) {
    WMCallback *cb = (WMCallback *)arg;
    if (cb->errcode != 0) {
        WH_SetError(cb->errcode);
        WH_ChangeSysState(9);
        return;
    }
    if (!WH_StateInStartChild()) {
        WH_ChangeSysState(9);
    }
}

BOOL WH_StateInStartChild(void) {
    int err;
    if (g_WhSysState == 4 || g_WhSysState == 5 || g_WhSysState == 6) {
        return 1;
    }
    WH_ChangeSysState(3);
    err = WM_StartConnectEx((void *)WH_StateOutStartChild, g_WhBssDescBuf, 0, 1, (u16)((g_WhChildWepCallback != 0) ? 1 : 0));
    if (err != 2) {
        WH_SetError(err);
        return 0;
    }
    return 1;
}

void WH_StateOutStartChild(void *arg) {
    WMCallback *cb = (WMCallback *)arg;
    if (cb->errcode != 0) {
        WH_SetError(cb->errcode);
        if (cb->errcode == 0xc) {
            WH_ChangeSysState(9);
        } else if (cb->errcode == 0xb) {
            WH_ChangeSysState(9);
        } else if (cb->errcode == 1) {
            WH_ChangeSysState(8);
        } else {
            WH_ChangeSysState(9);
        }
        return;
    }

    if (cb->channel == 8) {
        return;
    }
    if (cb->channel == 7) {
        WH_ChangeSysState(4);
        if (!WH_StateInStartChildMP()) {
            WH_ChangeSysState(3);
            return;
        }
        g_WhChannelBusyRatio = cb->ccaBusyRatio;
        return;
    }
    if (cb->channel == 6) {
        return;
    }
    if (cb->channel == 9) {
        WH_SetError(0x14);
        WH_ChangeSysState(9);
        return;
    }
    WH_ChangeSysState(9);
}

BOOL WH_StateInStartChildMP(void) {
    int err = WM_StartMPEx((void *)WH_StateOutStartChildMP, g_WhRecvBuf, (u16)g_WhRecvBufSize, g_WhSendBuf, (u16)g_WhSendBufSize, 1, 0, 0, 0, 0, 0);
    if (err != 2) {
        WH_SetError(err);
        return 0;
    }
    return 1;
}

void WH_StateOutStartChildMP(void *arg) {
    WMCallback *cb = (WMCallback *)arg;
    if (cb->errcode != 0) {
        if (cb->errcode == 0xf) {
            return;
        }
        if (cb->errcode == 9) {
            return;
        }
        if (cb->errcode == 0xd) {
            return;
        }
        WH_SetError(cb->errcode);
        WH_Reset();
        return;
    }

    switch (cb->state) {
    case 0xa:
        if (g_WhConnectMode == 3) {
            if (g_WhSysState == 6) {
                return;
            }
            if (g_WhSysState == 4) {
                if (!WH_StateInStartChildKeyShare()) {
                    WH_Finalize();
                }
                return;
            }
        } else if (g_WhConnectMode == 5) {
            int err = WM_StartDataSharing(g_WhDsInfo, 0xd, 0xffff, 0xc, 1);
            if (err != 0) {
                WH_SetError(err);
                WH_Finalize();
                return;
            }
            WH_ChangeSysState(5);
            return;
        }
        WH_ChangeSysState(4);
        break;
    case 0xb:
    case 0xc:
    case 0xd:
        break;
    default:
        break;
    }
}

BOOL WH_StateInStartChildKeyShare(void) {
    int err;
    if (g_WhSysState == 6) {
        return 1;
    }
    if (g_WhSysState != 4) {
        return 0;
    }
    WH_ChangeSysState(6);
    err = WM_StartKeySharing((void *)WH_StateOutStartChildKeyShare, g_WhKeyShareBuf);
    if (err != 2) {
        WH_SetError(err);
        return 0;
    }
    return 1;
}

void WH_StateOutStartChildKeyShare(void *arg) {
    WMCallback *cb = (WMCallback *)arg;
    if (cb->errcode != 0) {
        WH_SetError(cb->errcode);
    }
}

BOOL WH_StateInEndChildKeyShare(void) {
    int err;
    if (g_WhSysState != 6) {
        return 0;
    }
    WH_ChangeSysState(3);
    err = WM_EndKeySharing((void *)WH_StateOutEndParentKeyShare);
    if (err != 2) {
        WH_SetError(err);
        return 0;
    }
    return 1;
}

BOOL WH_StateInEndChildMP(void) {
    int err;
    WH_ChangeSysState(3);
    err = WM_EndMP((void *)WH_StateOutEndChildMP);
    if (err != 2) {
        WH_SetError(err);
        return 0;
    }
    return 1;
}

void WH_StateOutEndChildMP(void *arg) {
    WMCallback *cb = (WMCallback *)arg;
    if (cb->errcode != 0) {
        WH_SetError(cb->errcode);
        WH_Finalize();
        return;
    }
    if (!WH_StateInEndChild()) {
        WH_ChangeSysState(9);
    }
}

BOOL WH_StateInEndChild(void) {
    int err;
    WH_ChangeSysState(3);
    err = WM_Disconnect((void *)WH_StateOutEndChild, 0);
    if (err != 2) {
        WH_SetError(err);
        WH_Reset();
        return 0;
    }
    return 1;
}

void WH_StateOutEndChild(void *arg) {
    WMCallback *cb = (WMCallback *)arg;
    if (cb->errcode != 0) {
        WH_SetError(cb->errcode);
        return;
    }
    WH_ChangeSysState(1);
}

BOOL WH_StateInReset(void) {
    int err;
    WH_ChangeSysState(3);
    err = WM_Reset((void *)WH_StateOutReset);
    if (err != 2) {
        WH_SetError(err);
        return 0;
    }
    return 1;
}

void WH_StateOutReset(void *arg) {
    WMCallback *cb = (WMCallback *)arg;
    if (cb->errcode != 0) {
        WH_ChangeSysState(9);
        WH_SetError(cb->errcode);
        return;
    }
    WH_ChangeSysState(1);
}

BOOL WH_StateInSetMPData(const void *data, u16 size, void *cb) {
    int err;
    DC_FlushRange(g_WhSendBuf, g_WhSendBufSize);
    err = WM_SetMPDataToPortEx((void *)WH_StateOutSetMPData, cb, data, size, 0xffff, 0xe, 2);
    if (err != 2) {
        return 0;
    }
    return 1;
}

void WH_StateOutSetMPData(void *arg) {
    WMCallback *cb = (WMCallback *)arg;
    if (cb->errcode != 0 && cb->errcode != 0xf) {
        WH_SetError(cb->errcode);
        return;
    }
    if (cb->callback != 0) {
        cb->callback(cb->errcode == 0);
    }
}

void WH_PortReceiveCallback(void *arg) {
    WMCallback *cb = (WMCallback *)arg;
    if (cb->errcode != 0) {
        WH_SetError(cb->errcode);
        return;
    }
    if (g_WhReceiverCallback == 0) {
        return;
    }
    if (cb->state == 0x15) {
        g_WhReceiverCallback(cb->aid, (u16 *)cb->data, cb->length);
    } else if (cb->state == 9) {
        g_WhReceiverCallback(cb->aid, 0, 0);
    }
}

void WH_StateOutEnd(void *arg) {
    WMCallback *cb = (WMCallback *)arg;
    if (cb->errcode != 0) {
        WH_ChangeSysState(0xa);
        return;
    }
    WH_ChangeSysState(0);
}

void WH_SetGgid(u32 ggid) {
    g_WhParentParam.ggid = ggid;
}

int WH_GetLinkLevel(void) {
    return WM_GetAID();
}

u16 WH_GetBitmap(void) {
    return g_WhConnectBitmap;
}

int WH_GetSystemState(void) {
    return g_WhSysState;
}

int WH_GetLastError(void) {
    return g_WhErrCode;
}

BOOL WH_StartMeasureChannel(void) {
    u16 mac[3];
    u32 seed;
    u16 err;

    OS_GetMacAddress(mac);
    {
        u32 v = HW_VBLANK_COUNT_BUF;
        seed = mac[2] + (mac[1] + (mac[0] + v));
    }
    *(volatile u32 *)&g_WhRandState = seed;
    g_WhRandState = seed * 69069 + 12345;
    g_WhSelectedChannel = 0;
    g_WhMinBusyRatio = 101;
    WH_ChangeSysState(3);
    err = WH_StateInMeasureChannel(1);
    if (err == 0x18) {
        WH_SetError(0x18);
        WH_ChangeSysState(9);
        return 0;
    }
    if (err != 2) {
        WH_SetError(err);
        WH_ChangeSysState(9);
        return 0;
    }
    return 1;
}

u16 WH_StateInMeasureChannel(u16 channel) {
    u16 allowedChannel = WM_GetAllowedChannel();
    if (allowedChannel == 0x8000) {
        WH_SetError(3);
        WH_ChangeSysState(9);
        return 3;
    }
    if (allowedChannel == 0) {
        WH_SetError(0x16);
        WH_ChangeSysState(9);
        return 0x18;
    }
    while (((1 << (channel - 1)) & allowedChannel) == 0) {
        channel++;
        if (channel > 16) {
            return 0x18;
        }
    }
    return (u16)WH_MeasureChannelOnce((void *)WH_StateOutMeasureChannel, channel);
}

void WH_StateOutMeasureChannel(void *arg) {
    WMCallback *cb = (WMCallback *)arg;
    u16 channel;
    u16 minBusy;
    u16 err;

    if (cb->errcode != 0) {
        WH_SetError(cb->errcode);
        WH_ChangeSysState(9);
        return;
    }

    minBusy = cb->ccaBusyRatio;
    channel = cb->channel;
    if (g_WhMinBusyRatio > minBusy) {
        g_WhMinBusyRatio = minBusy;
        g_WhMeasureChannelBitmap = (u16)(1 << (channel - 1));
    } else if (g_WhMinBusyRatio == minBusy) {
        g_WhMeasureChannelBitmap |= 1 << (channel - 1);
    }

    err = WH_StateInMeasureChannel((u16)(channel + 1));
    if (err == 0x18) {
        WH_ChangeSysState(7);
        return;
    }
    if (err == 2) {
        return;
    }
    WH_ChangeSysState(9);
}

int WH_MeasureChannelOnce(void *cb, u16 channel) {
    return WM_MeasureChannel(cb, 3, 17, channel, 30);
}

u16 WH_GetMeasureChannel(void) {
    WH_ChangeSysState(1);
    g_WhSelectedChannel = (u16)WH_SelectChannelFromBitmap(g_WhMeasureChannelBitmap);
    return g_WhSelectedChannel;
}

s16 WH_SelectChannelFromBitmap(u16 bitmap) {
    s16 i;
    s16 channel = 0;
    u16 num = 0;
    u16 select;

    for (i = 0; i < 16; i++) {
        if (bitmap & (1 << i)) {
            channel = (s16)(i + 1);
            num++;
        }
    }
    if (num <= 1) {
        return channel;
    }

    g_WhRandState = g_WhRandState * 69069 + 12345;
    select = (u16)((num * (g_WhRandState & 0xff)) >> 8);
    for (i = 0; i < 16; i++) {
        if (bitmap & 1) {
            if (select == 0) {
                return (s16)(i + 1);
            }
            select--;
        }
        bitmap >>= 1;
    }
    return 0;
}

BOOL WH_Initialize(void) {
    g_WhRecvBufSize = 0;
    g_WhSendBufSize = 0;
    g_WhReceiverCallback = 0;
    g_WhChannelBusyRatio = 0;
    g_WhConnectBitmap = 1;
    g_WhErrCode = 0;
    g_WhParentParam.userGameInfo = 0;
    g_WhParentParam.userGameInfoLength = 0;
    g_WhJudgeAcceptFunc = 0;
    if (!WH_StateInInitialize()) {
        return 0;
    }
    return 1;
}

void WH_IndicateHandler(void *arg) {
    WMCallback *cb = (WMCallback *)arg;
    if (cb->errcode == 8) {
        WH_ChangeSysState(9);
        OS_Terminate();
    }
}

BOOL WH_StateInInitialize(void) {
    int err;
    WH_ChangeSysState(3);
    err = WM_Initialize(g_WhWmSysBuf, (void *)WH_StateInInitializeCallback, 2);
    if (err != 2) {
        WH_SetError(err);
        WH_ChangeSysState(0xa);
        return 0;
    }
    return 1;
}

void WH_StateInInitializeCallback(void *arg) {
    WMCallback *cb = (WMCallback *)arg;
    if (cb->errcode != 0) {
        WH_SetError(cb->errcode);
        WH_ChangeSysState(0xa);
        return;
    }
    {
        int err = WM_SetIndCallback((void *)WH_IndicateHandler);
        if (err != 0) {
            WH_SetError(err);
            WH_ChangeSysState(0xa);
            return;
        }
    }
    WH_ChangeSysState(1);
}

BOOL WH_ParentConnect(int mode, u16 tgid, u16 channel) {
    g_WhRecvBufSize = 0x340;
    g_WhSendBufSize = 0xe0;
    g_WhConnectMode = mode;
    WH_ChangeSysState(3);
    g_WhParentParam.tgid = tgid;
    g_WhParentParam.channel = channel;
    g_WhParentParam.beaconPeriod = WM_GetDispersionBeaconPeriod();
    g_WhParentParam.parentMaxSize = 0xc4;
    g_WhParentParam.childMaxSize = 0xc;
    g_WhParentParam.entryFlag = 1;
    g_WhParentParam.maxEntry = 0xf;
    g_WhParentParam.csFlag = 0;
    g_WhParentParam.multiBootFlag = 0;
    g_WhParentParam.ksFlag = (u16)((mode == 2) ? 1 : 0);
    if (mode == 0 || mode == 2 || mode == 4) {
        return WH_StateInSetParentParam();
    }
    return 0;
}

BOOL WH_ChildConnect(int mode, const void *bssDesc) {
    g_WhRecvBufSize = 0x200;
    g_WhSendBufSize = 0x20;
    g_WhConnectMode = mode;
    WH_ChangeSysState(3);
    if (mode == 1 || mode == 3 || mode == 5) {
        MI_CpuCopy8(bssDesc, g_WhBssDescBuf, 0xc0);
        DC_FlushRange(g_WhBssDescBuf, 0xc0);
        if (g_WhChildWepCallback != 0) {
            return WH_StateInSetChildWEPKey();
        } else {
            return WH_StateInStartChild();
        }
    }
    return 0;
}

void WH_SetJudgeAcceptFunc(void *cb) {
    g_WhJudgeAcceptFunc = cb;
}

void WH_SetReceiver(void (*cb)(u16, u16 *, u16)) {
    g_WhReceiverCallback = cb;
    if (WM_SetPortCallback(0xe, (void *)WH_PortReceiveCallback, 0) != 0) {
        WH_ChangeSysState(9);
    }
}

BOOL WH_SendData(const void *data, u16 size, void *cb) {
    return WH_StateInSetMPData(data, size, cb);
}

void *WH_GetSharedDataAdr(u16 aid) {
    return WM_GetSharedDataAddress(g_WhDsInfo, g_WhDsDataSet, aid);
}

BOOL WH_StepDS(void *sendData) {
    int err = WM_StepDataSharing(g_WhDsInfo, sendData, g_WhDsDataSet);
    if (err == 7) {
        return 1;
    }
    if (err == 5) {
        WH_SetError(err);
        return 0;
    }
    if (err != 0) {
        WH_SetError(err);
        return 0;
    }
    return 1;
}

void WH_Reset(void) {
    if (!WH_StateInReset()) {
        WH_ChangeSysState(0xa);
    }
}

void WH_Finalize(void) {
    if (g_WhSysState == 1) {
        return;
    }
    if (g_WhSysState != 6 && g_WhSysState != 5 && g_WhSysState != 4) {
        WH_ChangeSysState(3);
        WH_Reset();
        return;
    }
    WH_ChangeSysState(3);
    switch (g_WhConnectMode) {
    case 3:
        if (!WH_StateInEndChildKeyShare()) {
            WH_Reset();
        }
        break;
    case 1:
    case 5:
        if (!WH_StateInEndChildMP()) {
            WH_Reset();
        }
        break;
    case 2:
        if (!WH_StateInEndParentKeyShare()) {
            WH_Reset();
        }
        break;
    case 0:
    case 4:
        if (!WH_StateInEndParentMP()) {
            WH_Reset();
        }
        break;
    }
}

BOOL WH_End(void) {
    WH_ChangeSysState(3);
    if (WM_End((void *)WH_StateOutEnd) != 2) {
        WH_ChangeSysState(9);
        return 0;
    }
    return 1;
}

u16 WH_GetCurrentAid(void) {
    return g_WhChannelBusyRatio;
}
