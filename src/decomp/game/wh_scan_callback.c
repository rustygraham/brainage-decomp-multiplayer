#include "game/wireless.h"
typedef signed char s8;
typedef unsigned char u8;
typedef signed short s16;
typedef unsigned short u16;
typedef signed int s32;
typedef unsigned int u32;

typedef struct {
    u16 apiid;
    u16 errcode;
    u16 pad04[2];
    u16 state;
    u8 pad0a[0x2c];
    u16 gameInfoLength;
    u8 pad38[0x4];
    u32 ggid;
    u8 pad40[0x3];
    u8 attr;
} WmScanCallback;


extern void WH_SetError(s32 err);
extern void WH_ChangeSysState(s32 state);
extern s32 WH_StateInEndScan(void);
extern void DC_InvalidateRange(void *addr, u32 size);
extern s32 WM_IsBssDescDownloadStation(void *bssDesc);
extern s32 WH_StateInStartScan(void);

extern s32 g_WhSysState;
extern u8 g_WhBssDescBuf[];
extern s32 g_WhScanFilterFlag;
extern void (*g_WhScanCallback)(void *);
extern WmParentParam g_WhParentParam;
extern u16 g_WhAutoConnectFlag;

void WH_StateOutStartScan(WmScanCallback *cb) {
    if (cb->errcode != 0) {
        WH_SetError(cb->errcode);
        WH_ChangeSysState(9);
        return;
    }

    if (g_WhSysState != 2) {
        if (!WH_StateInEndScan()) {
            WH_ChangeSysState(9);
        }
        return;
    }

    switch (cb->state) {
        case 3:
            return;
        case 4:
            break;
        case 5:
            DC_InvalidateRange(g_WhBssDescBuf, 0xc0);
            if (g_WhScanFilterFlag != 0) {
                if (WM_IsBssDescDownloadStation(g_WhBssDescBuf)) {
                    if (g_WhScanCallback != 0) {
                        g_WhScanCallback(g_WhBssDescBuf);
                    }
                    break;
                }
            }
            if (cb->gameInfoLength >= 8 && cb->ggid == g_WhParentParam.ggid && (cb->attr & 3) == 1) {
                if (g_WhScanCallback != 0) {
                    g_WhScanCallback(g_WhBssDescBuf);
                }
                if (g_WhAutoConnectFlag != 0) {
                    if (!WH_StateInEndScan()) {
                        WH_ChangeSysState(9);
                    }
                    return;
                }
            }
            break;
    }

    if (!WH_StateInStartScan()) {
        WH_ChangeSysState(9);
    }
}
