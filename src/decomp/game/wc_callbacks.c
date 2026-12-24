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
    u16 f8;
    u16 fa;
} WMCallbackEx;


typedef struct {
    void *scanBuf;
    u16 channel;
    u16 maxChannelTime;
    u8 bssid[6];
} WMScanParamEx;


extern u16 g_WcAid;
extern u16 g_WcTgidCounter;
extern int g_WcScanDlpStationMode;
extern int g_WcSsidCheckEnabled;
extern WmBssDesc *g_WcBssDesc;
extern WMScanParamEx *g_WcScanParam;
extern WmParentParam *g_WcParentParam;
extern void (*g_WcMpRecvCallback)(u16 aid, void *data, u16 len);
extern void (*g_WcEventCallback)(void *arg);
extern WmParentParam *g_WcUserParentParam;
extern int g_WcMpSendReady;
extern int g_WcUseDataSharing;
extern void *g_WcSsidBuf;
extern int g_WcState;
extern int g_WcStatus;
extern void (*g_WcScanFoundCallback)(void *bssDesc);

extern void DC_InvalidateRange(void *buf, u32 size);
extern int WM_Finish(void);
extern int WM_SetPortCallback(u16 port, void *cb, u16 flag);
extern int WM_IsBssDescDownloadStation(void *bssDesc);
extern int DlpStation_MatchBeaconGgid(u32 ggid, void *bssDesc, void *ssid, int len, int arg4);

extern void Wc_FreeBuffers(void);
extern BOOL Wc_SetMpData(const void *data, u16 size);
extern BOOL Wc_StartDataSharing(void);
extern BOOL Wc_StartMP(void);
extern BOOL Wc_StartConnect(void);
extern BOOL Wc_EndScan(void);
extern BOOL Wc_StartScan(void);
extern BOOL Wc_StartParentCore(void);
extern BOOL Wc_SetParentParam(void);
extern BOOL Wc_Reset(void);
extern BOOL Wc_SetIndCallback(void);
extern BOOL Wc_PowerOff(void);
extern BOOL Wc_PowerOn(void);
extern BOOL Wc_Disable(void);
extern BOOL Wc_Enable(void);

extern void Wc_NextScanChannel(void);
extern void Wc_InitScanParam(void);
extern void Wc_InitParentParam(void);
extern void Wc_StartChild(void);
extern void Wc_StartParent(void);

void Wc_Finish(void) {
    if (g_WcUseDataSharing == 0) {
        WM_SetPortCallback(4, 0, 0);
    }
    switch (g_WcStatus) {
    case 0:
    case 1:
        if (WM_Finish() == 0) {
            Wc_FreeBuffers();
        }
        break;
    }
}

void Wc_StartParent(void) {
    switch (g_WcStatus) {
    case 0:
        g_WcStatus = 2;
        g_WcState = 3;
        Wc_Enable();
        break;
    case 1:
    case 3:
        break;
    case 2:
        g_WcState = 3;
        break;
    case 4:
        g_WcStatus = 2;
        g_WcState = 3;
        Wc_Reset();
        break;
    }
}

void Wc_StartChild(void) {
    switch (g_WcStatus) {
    case 0:
        g_WcStatus = 2;
        g_WcState = 4;
        Wc_Enable();
        break;
    case 1:
    case 4:
        break;
    case 2:
        g_WcState = 4;
        break;
    case 3:
        g_WcStatus = 2;
        g_WcState = 4;
        Wc_Reset();
        break;
    }
}

void Wc_End(void) {
    switch (g_WcStatus) {
    case 0:
    case 1:
        break;
    case 2:
        g_WcState = 0;
        break;
    case 3:
    case 4:
        g_WcStatus = 2;
        g_WcState = 0;
        Wc_Reset();
        break;
    }
}

int Wc_GetStatus(void) {
    return g_WcStatus;
}

u16 Wc_GetAid(void) {
    return g_WcAid;
}

void Wc_SendData(const void *data, u16 size) {
    if (g_WcUseDataSharing != 0) {
        return;
    }
    if (size > g_WcUserParentParam->childMaxSize) {
        return;
    }
    if (g_WcMpSendReady != 0) {
        g_WcMpSendReady = 0;
        Wc_SetMpData(data, size);
    }
}

void Wc_SetMpReceiveCallback(void (*cb)(u16, void *, u16)) {
    g_WcMpRecvCallback = cb;
}

void Wc_SetEventCallback(void (*cb)(void *)) {
    g_WcEventCallback = cb;
}

void Wc_EnableSsidCheck(void) {
    g_WcSsidCheckEnabled = 1;
}

void Wc_InitParentParam(void) {
    MIi_CpuCopy32(g_WcUserParentParam, g_WcParentParam, 0x40);
    g_WcParentParam->beaconPeriod = WM_GetDispersionBeaconPeriod();
    g_WcTgidCounter++;
    g_WcParentParam->tgid = g_WcTgidCounter;
}

void Wc_InitScanParam(void) {
    g_WcScanParam->scanBuf = g_WcBssDesc;
    g_WcScanParam->channel = g_WcUserParentParam->channel;
    g_WcScanParam->maxChannelTime = WM_GetDispersionScanPeriod();
    g_WcScanParam->bssid[0] = 0xff;
    g_WcScanParam->bssid[1] = 0xff;
    g_WcScanParam->bssid[2] = 0xff;
    g_WcScanParam->bssid[3] = 0xff;
    g_WcScanParam->bssid[4] = 0xff;
    g_WcScanParam->bssid[5] = 0xff;
}

void Wc_NextScanChannel(void) {
    u16 allowed = WM_GetAllowedChannel();
    if (allowed != 0) {
        int i;
        u16 ch = g_WcScanParam->channel;
        for (i = 0; i < 16; i++) {
            if (allowed & (1 << ((ch + i) % 16))) {
                g_WcScanParam->channel = (u16)(((ch + i) % 16) + 1);
                return;
            }
        }
    }
}

void Wc_EnableCoreCallback(void *arg) {
    WMCallbackEx *cb = (WMCallbackEx *)arg;
    if (cb->errcode == 0) {
        switch (g_WcState) {
        case 0:
            Wc_Disable();
            break;
        case 3:
        case 4:
            Wc_PowerOn();
            break;
        }
    } else {
        g_WcStatus = 1;
    }
}

void Wc_DisableCallback(void *arg) {
    WMCallbackEx *cb = (WMCallbackEx *)arg;
    if (cb->errcode == 0) {
        switch (g_WcState) {
        case 0:
            g_WcStatus = 0;
            break;
        case 3:
            g_WcStatus = 0;
            Wc_StartParent();
            break;
        case 4:
            g_WcStatus = 0;
            Wc_StartChild();
            break;
        }
    } else {
        g_WcStatus = 1;
    }
}

void Wc_PowerOnCallback(void *arg) {
    WMCallbackEx *cb = (WMCallbackEx *)arg;
    if (cb->errcode == 0) {
        switch (g_WcState) {
        case 0:
            Wc_PowerOff();
            break;
        case 3:
            if (Wc_SetIndCallback() != 0) {
                Wc_InitParentParam();
                if (Wc_SetParentParam() == 0) {
                    g_WcState = 0;
                    Wc_Reset();
                }
            }
            break;
        case 4:
            if (Wc_SetIndCallback() == 1) {
                Wc_InitScanParam();
                if (Wc_StartScan() == 0) {
                    g_WcState = 0;
                    Wc_Reset();
                }
            }
            break;
        }
    } else {
        g_WcStatus = 1;
    }
}

void Wc_EnableCallback(void *arg) {
    WMCallbackEx *cb = (WMCallbackEx *)arg;
    if (cb->errcode == 0) {
        switch (g_WcState) {
        case 0:
            Wc_Disable();
            break;
        case 3:
        case 4:
            Wc_PowerOn();
            break;
        }
    } else {
        g_WcStatus = 1;
    }
}

void Wc_IndicateCallback(void *arg) {
    WMCallbackEx *cb = (WMCallbackEx *)arg;
    if (cb->errcode == 8) {
        g_WcState = 1;
        g_WcStatus = 1;
    }
}

void Wc_ResetCallback(void *arg) {
    WMCallbackEx *cb = (WMCallbackEx *)arg;
    if (cb->errcode == 0) {
        g_WcAid = 0;
        if (g_WcEventCallback != 0) {
            g_WcEventCallback(arg);
        }
        switch (g_WcState) {
        case 0:
            Wc_PowerOff();
            break;
        case 3:
            Wc_InitParentParam();
            if (Wc_SetParentParam() == 0) {
                g_WcState = 0;
                Wc_Reset();
            }
            break;
        case 4:
            Wc_InitScanParam();
            if (Wc_StartScan() == 0) {
                g_WcState = 0;
                Wc_Reset();
            }
            break;
        }
    } else {
        g_WcStatus = 1;
    }
}

void Wc_SetParentParamCallback(void *arg) {
    WMCallbackEx *cb = (WMCallbackEx *)arg;
    if (cb->errcode == 0) {
        switch (g_WcState) {
        case 0:
            Wc_Reset();
            break;
        case 3:
            if (Wc_StartParentCore() == 0) {
                g_WcState = 0;
                Wc_Reset();
            }
            break;
        case 4:
            g_WcState = 4;
            Wc_Reset();
            break;
        }
    } else {
        g_WcState = 0;
        Wc_Reset();
    }
}

void Wc_StartParentCallback(void *arg) {
    WMCallbackEx *cb = (WMCallbackEx *)arg;
    if (cb->errcode == 0) {
        switch (cb->f8) {
        case 0:
            g_WcAid = 0;
            switch (g_WcState) {
            case 0:
                Wc_Reset();
                break;
            case 3:
                if (Wc_StartMP() == 0) {
                    g_WcState = 0;
                    Wc_Reset();
                }
                break;
            case 4:
                g_WcState = 4;
                Wc_Reset();
                break;
            }
            break;
        case 2:
            break;
        case 7:
            if (g_WcEventCallback != 0) {
                g_WcEventCallback(arg);
            }
            break;
        case 9:
            if (g_WcEventCallback != 0) {
                g_WcEventCallback(arg);
            }
            break;
        }
    } else {
        g_WcState = 0;
        Wc_Reset();
    }
}

void Wc_StartScanCallback(void *arg) {
    WMCallbackEx *cb = (WMCallbackEx *)arg;
    if (cb->errcode == 0) {
        switch (g_WcState) {
        case 0:
            Wc_Reset();
            break;
        case 3:
            if (Wc_EndScan() == 0) {
                g_WcState = 0;
                Wc_Reset();
            }
            break;
        case 4:
            switch (cb->f8) {
            case 5:
                DC_InvalidateRange(g_WcBssDesc, 0xc0);
                if (g_WcScanDlpStationMode != 0) {
                    if (WM_IsBssDescDownloadStation(g_WcBssDesc) != 0) {
                        if (g_WcScanFoundCallback != 0) {
                            g_WcScanFoundCallback(g_WcBssDesc);
                        }
                    }
                } else if (g_WcSsidCheckEnabled != 0) {
                    if (DlpStation_MatchBeaconGgid(g_WcUserParentParam->ggid, g_WcBssDesc, g_WcSsidBuf, 4, 0) == 0) {
                        if (Wc_EndScan() == 0) {
                            g_WcState = 0;
                            Wc_Reset();
                        }
                        break;
                    }
                } else {
                    if (g_WcBssDesc->gameInfoLength >= 8 && g_WcBssDesc->ggid == g_WcUserParentParam->ggid) {
                        if (Wc_EndScan() == 0) {
                            g_WcState = 0;
                            Wc_Reset();
                        }
                        break;
                    }
                }
            case 4:
                Wc_NextScanChannel();
                if (Wc_StartScan() == 0) {
                    g_WcState = 0;
                    Wc_Reset();
                }
                break;
            default:
                g_WcStatus = 2;
                g_WcState = 0;
                Wc_Reset();
                break;
            }
            break;
        }
    } else {
        g_WcState = 0;
        Wc_Reset();
    }
}

void Wc_EndScanCallback(void *arg) {
    WMCallbackEx *cb = (WMCallbackEx *)arg;
    if (cb->errcode == 0) {
        switch (g_WcState) {
        case 0:
            Wc_PowerOff();
            break;
        case 3:
            Wc_InitParentParam();
            if (Wc_SetParentParam() == 0) {
                g_WcState = 0;
                Wc_Reset();
            }
            break;
        case 4:
            if (Wc_StartConnect() == 0) {
                g_WcState = 0;
                Wc_Reset();
            }
            break;
        }
    } else {
        g_WcState = 0;
        Wc_Reset();
    }
}

void Wc_StartConnectCallback(void *arg) {
    WMCallbackEx *cb = (WMCallbackEx *)arg;
    if (cb->errcode == 0) {
        switch (g_WcState) {
        case 0:
        case 3:
            if (g_WcStatus != 2) {
                Wc_Reset();
            }
            break;
        case 4:
            switch (cb->f8) {
            case 6:
            case 8:
                break;
            case 7:
                g_WcAid = cb->fa;
                if (g_WcStatus != 4) {
                    if (Wc_StartMP() == 0) {
                        g_WcState = 0;
                        Wc_Reset();
                    }
                }
                break;
            case 9:
                g_WcState = 0;
                if (g_WcStatus != 2) {
                    Wc_Reset();
                }
                break;
            default:
                g_WcStatus = 2;
                g_WcState = 0;
                Wc_Reset();
                break;
            }
            break;
        }
    } else {
        g_WcState = 0;
        Wc_Reset();
    }
}

void Wc_StartMPCallback(void *arg) {
    WMCallbackEx *cb = (WMCallbackEx *)arg;
    if (cb->errcode == 0) {
        switch (cb->state) {
        case 0xa:
            switch (g_WcState) {
            case 0:
                Wc_Reset();
                break;
            case 3:
            case 4:
                if (g_WcUseDataSharing != 0) {
                    if (Wc_StartDataSharing() == 0) {
                        g_WcState = 0;
                        Wc_Reset();
                    } else {
                        g_WcStatus = g_WcState;
                    }
                } else {
                    g_WcMpSendReady = 1;
                    g_WcStatus = *(volatile int *)&g_WcState;
                    if (g_WcEventCallback != 0) {
                        g_WcEventCallback(arg);
                    }
                }
                break;
            }
            break;
        case 0xb:
        case 0xc:
            break;
        }
    } else {
        switch (cb->errcode) {
        case 9:
        case 0xd:
        case 0xf:
            break;
        default:
            g_WcStatus = 2;
            g_WcState = 0;
            Wc_Reset();
            break;
        }
    }
}
