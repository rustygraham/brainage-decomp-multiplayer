#include "sdk/nitro.h"
#include "game/wireless.h"
typedef unsigned char u8;
typedef unsigned short u16;
typedef unsigned int u32;
typedef int BOOL;

typedef struct {
    u16 apiid;
    u16 errcode;
    u16 state;
    u16 pad6;
    u16 state2;
    u8 padA[6];
    u16 aid;
} WMCallback;

typedef struct {
    void *scanBuf;
    volatile u16 channel;
    u16 maxChannelTime;
    u16 bssid[3];
} WMScanParam;


extern u16 g_WhConnectBitmap;
extern u16 g_WhAutoConnectFlag;
extern u16 g_WhChannelBusyRatio;
extern u16 g_WhScanTargetChannel;
extern BOOL (*g_WhJudgeAcceptFunc)(void *arg);
extern int g_WhConnectMode;
extern int g_WhErrCode;
extern int g_WhRecvBufSize;
extern u16 (*g_WhParentWepCallback)(void *key, void *parentParam);
extern void *g_WhScanCallback;
extern int g_WhSysState;
extern u32 g_WhSendBufSize;
extern u8 g_WhWepKeyBuf[];
extern WMScanParam g_WhScanParam;
extern u8 g_WhParentParam[];
extern u8 g_WhKeyShareBuf[];
extern u8 g_WhBssDescBuf[];
extern u8 g_WhSendBuf[];
extern u8 g_WhRecvBuf[];
extern u8 g_WhDsInfo[];
extern MbpState g_MbpState;
extern MbpChildEntry g_MbpChildEntries[];
extern u16 *data_020d1570[];

extern int WM_StartScan(void *cb, WMScanParam *param);
extern int WM_StartParent(void *cb);
extern int WM_StartMPEx(void *cb, void *recvBuf, u16 recvBufSize, void *sendBuf, u16 sendBufSize, u16 mpFreq, u16 defaultRetryCount, BOOL minPollBmpMode, BOOL singlePacketMode, BOOL fixFreqMode, BOOL ignoreFatalError);
extern int WM_StartDataSharing(void *dsInfo, u16 port, u16 aidBitmap, u16 dataLength, BOOL doubleMode);
extern int WM_EndKeySharing(void *cb);
extern int WM_StartKeySharing(void *cb, void *buf);

extern void WH_Reset(void);
extern void WH_StateOutStartScan(void *arg);
extern BOOL WH_StateInStartScan(void);
extern void WH_StateOutEndParent(void *arg);
extern BOOL WH_StateInEndParent(void);
extern void WH_StateOutEndParentMP(void *arg);
extern BOOL WH_StateInEndParentMP(void);
extern void WH_StateOutEndParentKeyShare(void *arg);
extern void WH_StateOutStartParentKeyShare(void *arg);
extern BOOL WH_StateInStartParentKeyShare(void);
extern void WH_StateOutStartParentMP(void *arg);
extern BOOL WH_StateInStartParentMP(void);
extern void WH_StateOutStartParent(void *arg);
extern BOOL WH_StateInStartParent(void);
extern void WH_StateOutSetParentWEPKey(void *arg);
extern BOOL WH_StateInSetParentWEPKey(void);
extern void WH_StateOutSetParentParam(void *arg);
extern void WH_SetError(int err);
extern void WH_ChangeSysState(int state);

static inline BOOL IsSameMac(const u8 *a, const u8 *b) {
    return (a[0] == b[0] && a[1] == b[1] && a[2] == b[2] &&
            a[3] == b[3] && a[4] == b[4] && a[5] == b[5]);
}

void MBP_ChangeState(u16 val) {
    g_MbpState.state = val;
}

u16 MBP_GetState(void) {
    return g_MbpState.state;
}

u16 MBP_GetChildBmp(int idx) {
    return *data_020d1570[idx];
}

int MBP_GetChildState(u16 aid) {
    MbpState st;
    u32 enabled = OS_DisableInterrupts();
    u16 bit = (u16)(1 << aid);
    if ((g_MbpState.connectChildBmp & bit) == 0) {
        OS_RestoreInterrupts(enabled);
        return 0;
    }
    MI_CpuCopy8(&g_MbpState, &st, sizeof(st));
    OS_RestoreInterrupts(enabled);
    if (st.requestChildBmp & bit) return 2;
    if (st.entryChildBmp & bit) return 3;
    if (st.downloadChildBmp & bit) return 4;
    if (st.bootableChildBmp & bit) return 5;
    if (st.rebootChildBmp & bit) return 6;
    return 1;
}

MbpChildEntry *MBP_GetChildInfo(int aid) {
    if (g_MbpState.connectChildBmp & (1 << aid)) {
        return &g_MbpChildEntries[aid - 1];
    }
    return 0;
}

u16 MBP_GetChildAidByMac(const u8 *mac) {
    u16 aid;
    for (aid = 1; aid < 16; aid++) {
        if (g_MbpState.connectChildBmp & (1 << aid)) {
            if (IsSameMac(mac, g_MbpChildEntries[aid - 1].mac)) {
                return g_MbpChildEntries[aid - 1].aid;
            }
        }
    }
    return 0;
}

void WH_ChangeSysState(int state) {
    g_WhSysState = state;
}

void WH_SetError(int err) {
    if (g_WhSysState == 9 || g_WhSysState == 0xa) {
        return;
    }
    g_WhErrCode = err;
}

BOOL WH_StateInSetParentParam(void) {
    int err;
    WH_ChangeSysState(3);
    err = WM_SetParentParameter((void *)WH_StateOutSetParentParam, g_WhParentParam);
    if (err != 2) {
        WH_SetError(err);
        WH_ChangeSysState(9);
        return 0;
    }
    return 1;
}

void WH_StateOutSetParentParam(void *arg) {
    WMCallback *cb = (WMCallback *)arg;
    if (cb->errcode != 0) {
        WH_SetError(cb->errcode);
        WH_ChangeSysState(9);
        return;
    }
    if (g_WhParentWepCallback != 0) {
        if (!WH_StateInSetParentWEPKey()) {
            WH_ChangeSysState(9);
        }
    } else {
        if (!WH_StateInStartParent()) {
            WH_ChangeSysState(9);
        }
    }
}

BOOL WH_StateInSetParentWEPKey(void) {
    u16 wepmode;
    int err;
    WH_ChangeSysState(3);
    wepmode = g_WhParentWepCallback(g_WhWepKeyBuf, g_WhParentParam);
    err = WM_SetWEPKey((void *)WH_StateOutSetParentWEPKey, wepmode, g_WhWepKeyBuf);
    if (err != 2) {
        WH_SetError(err);
        WH_ChangeSysState(9);
        return 0;
    }
    return 1;
}

void WH_StateOutSetParentWEPKey(void *arg) {
    WMCallback *cb = (WMCallback *)arg;
    if (cb->errcode != 0) {
        WH_SetError(cb->errcode);
        WH_ChangeSysState(9);
        return;
    }
    if (!WH_StateInStartParent()) {
        WH_ChangeSysState(9);
    }
}

BOOL WH_StateInStartParent(void) {
    int err;
    if (g_WhSysState == 4 || g_WhSysState == 5 || g_WhSysState == 6) {
        return 1;
    }
    err = WM_StartParent((void *)WH_StateOutStartParent);
    if (err != 2) {
        WH_SetError(err);
        return 0;
    }
    g_WhChannelBusyRatio = 0;
    g_WhConnectBitmap = 1;
    return 1;
}

void WH_StateOutStartParent(void *arg) {
    WMCallback *cb = (WMCallback *)arg;
    u16 aidBitmap = (u16)(1 << cb->aid);
    if (cb->errcode != 0) {
        WH_SetError(cb->errcode);
        WH_ChangeSysState(9);
        return;
    }

    switch (cb->state2) {
    case 7:
        if (g_WhJudgeAcceptFunc != 0) {
            if (!g_WhJudgeAcceptFunc(cb)) {
                int err = WM_Disconnect(0, cb->aid);
                if (err != 2) {
                    WH_SetError(err);
                    WH_ChangeSysState(9);
                }
                return;
            }
        }
        g_WhConnectBitmap |= aidBitmap;
        break;
    case 9:
        g_WhConnectBitmap &= ~aidBitmap;
        break;
    case 0:
        if (!WH_StateInStartParentMP()) {
            WH_ChangeSysState(9);
        }
        break;
    case 2:
        break;
    }
}

BOOL WH_StateInStartParentMP(void) {
    int err;
    if (g_WhSysState == 4 || g_WhSysState == 5 || g_WhSysState == 6) {
        return 1;
    }
    WH_ChangeSysState(4);
    err = WM_StartMPEx((void *)WH_StateOutStartParentMP, g_WhRecvBuf, (u16)g_WhRecvBufSize, g_WhSendBuf, (u16)g_WhSendBufSize, 1, 0, 0, 0, 0, 0);
    if (err != 2) {
        WH_SetError(err);
        return 0;
    }
    return 1;
}

void WH_StateOutStartParentMP(void *arg) {
    WMCallback *cb = (WMCallback *)arg;
    if (cb->errcode != 0) {
        WH_SetError(cb->errcode);
        WH_ChangeSysState(9);
        return;
    }

    switch (cb->state) {
    case 0xa:
        if (g_WhConnectMode == 2) {
            if (g_WhSysState == 4) {
                if (!WH_StateInStartParentKeyShare()) {
                    WH_ChangeSysState(9);
                }
                return;
            } else if (g_WhSysState == 6) {
                return;
            }
        } else if (g_WhConnectMode == 4) {
            int err = WM_StartDataSharing(g_WhDsInfo, 0xd, 0xffff, 0xc, 1);
            if (err != 0) {
                WH_SetError(err);
                WH_ChangeSysState(9);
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

BOOL WH_StateInStartParentKeyShare(void) {
    int err;
    WH_ChangeSysState(6);
    err = WM_StartKeySharing((void *)WH_StateOutStartParentKeyShare, g_WhKeyShareBuf);
    if (err != 2) {
        WH_SetError(err);
        return 0;
    }
    return 1;
}

void WH_StateOutStartParentKeyShare(void *arg) {
    WMCallback *cb = (WMCallback *)arg;
    if (cb->errcode != 0) {
        WH_SetError(cb->errcode);
        WH_ChangeSysState(9);
    }
}

BOOL WH_StateInEndParentKeyShare(void) {
    int err = WM_EndKeySharing((void *)WH_StateOutEndParentKeyShare);
    if (err != 2) {
        WH_SetError(err);
        return 0;
    }
    return 1;
}

void WH_StateOutEndParentKeyShare(void *arg) {
    WMCallback *cb = (WMCallback *)arg;
    if (cb->errcode != 0) {
        WH_SetError(cb->errcode);
        WH_Reset();
        return;
    }
    if (!WH_StateInEndParentMP()) {
        WH_Reset();
    }
}

BOOL WH_StateInEndParentMP(void) {
    int err;
    WH_ChangeSysState(3);
    err = WM_EndMP((void *)WH_StateOutEndParentMP);
    if (err != 2) {
        WH_SetError(err);
        return 0;
    }
    return 1;
}

void WH_StateOutEndParentMP(void *arg) {
    WMCallback *cb = (WMCallback *)arg;
    if (cb->errcode != 0) {
        WH_SetError(cb->errcode);
        WH_Reset();
        return;
    }
    if (!WH_StateInEndParent()) {
        WH_Reset();
    }
}

BOOL WH_StateInEndParent(void) {
    int err = WM_EndParent((void *)WH_StateOutEndParent);
    if (err != 2) {
        WH_SetError(err);
        return 0;
    }
    return 1;
}

void WH_StateOutEndParent(void *arg) {
    WMCallback *cb = (WMCallback *)arg;
    if (cb->errcode != 0) {
        WH_SetError(cb->errcode);
        return;
    }
    WH_ChangeSysState(1);
}

BOOL WH_StartScan(void *callback, const u16 *macAddr, u16 channel) {
    WH_ChangeSysState(2);
    g_WhScanCallback = callback;
    g_WhScanTargetChannel = channel;
    g_WhScanParam.channel = 0;
    g_WhAutoConnectFlag = 0;
    g_WhScanParam.bssid[2] = macAddr[2];
    g_WhScanParam.bssid[1] = macAddr[1];
    g_WhScanParam.bssid[0] = macAddr[0];
    if (!WH_StateInStartScan()) {
        WH_ChangeSysState(9);
        return 0;
    }
    return 1;
}

BOOL WH_StateInStartScan(void) {
    u16 allowedChannel = WM_GetAllowedChannel();
    int err;
    if (allowedChannel == 0x8000) {
        WH_SetError(3);
        return 0;
    }
    if (allowedChannel == 0) {
        WH_SetError(0x16);
        return 0;
    }
    if (g_WhScanTargetChannel == 0) {
        do {
            g_WhScanParam.channel++;
            if (g_WhScanParam.channel > 16) {
                g_WhScanParam.channel = 1;
            }
        } while ((allowedChannel & (1 << (g_WhScanParam.channel - 1))) == 0);
    } else {
        g_WhScanParam.channel = g_WhScanTargetChannel;
    }
    g_WhScanParam.maxChannelTime = WM_GetDispersionScanPeriod();
    g_WhScanParam.scanBuf = g_WhBssDescBuf;
    err = WM_StartScan((void *)WH_StateOutStartScan, &g_WhScanParam);
    if (err != 2) {
        WH_SetError(err);
        return 0;
    }
    return 1;
}
