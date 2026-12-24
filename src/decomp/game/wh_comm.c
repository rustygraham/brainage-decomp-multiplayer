#include "game/save_system.h"
#include "game/wireless.h"
#include "game/engine.h"
#include "sdk/nitro.h"
#include "game/ui_framework.h"
#include "web_net.h"

typedef unsigned char u8;
typedef signed char s8;
typedef unsigned short u16;
typedef signed short s16;
typedef unsigned int u32;
typedef signed int s32;
typedef unsigned long long u64;
typedef signed long long s64;
typedef volatile u8 vu8;
typedef volatile u16 vu16;
typedef volatile u32 vu32;
typedef int BOOL;

typedef struct WiFiHud {
    u8 pad0[0x258];
    s32 pos_x;
    s32 pos_y;
    u8 pad1[0x46c];
    s32 counter;
} WiFiHud;

typedef struct {
    u8 pad_00[0x14];
    u32 f14;
} GameReg;

typedef struct {
    u8 pad_00[0x48];
    u16 f48;
    u8 pad_4a[0xb6];
} MbDesc;

typedef struct {
    u8 pad0[0x10];
    u32 unk10;
    u8 pad14[0x1a];
    u16 unk2E;
} Unk0207E454Work;

typedef struct {
    u32 f0 : 8;
    u32 f1 : 24;
} Unk020DF7E0;

typedef struct {
    u32 tag : 8;
    u32 seq : 24;
} PacketHdr;

typedef struct {
    u8 pad0[0x10];
    s32 size_10;
    u8 pad14[0x1a];
    u16 flag_2e;
} PacketObj;

typedef struct {
    u16 f00;
    u16 f02;
    u8 mac[6];
    u16 f0a;
    u8 data0c[0x20];
    u16 f2c;
    u16 f2e;
    u16 f30;
    u16 f32;
    u16 f34;
    u16 f36;
    u16 f38;
    u16 f3a;
    u16 f3c;
    u16 f3e;
    u32 tail40[32];
} BssDesc;

typedef struct {
    u8 b[6];
} MacAddr;

typedef struct {
    u8 data[0x20];
} Block20;

typedef struct {
    u16 a;
    u16 b;
} Pair16;

typedef struct {
    u32 data[0x20];
} Block80;

typedef struct {
    u16 f_00;
    u16 f_02;
    MacAddr f_04;
    u16 f_0a;
    Block20 f_0c;
    u16 f_2c;
    Pair16 f_2e;
    u16 f_32;
    u16 f_34;
    u16 f_36;
    u16 f_38;
    u16 f_3a;
    u16 f_3c;
    u16 f_3e;
    Block80 f_40;
} Entry7E;

typedef struct {
    u16 state;
    u16 bmp2;
    u16 bmp4;
    u16 bmp6;
    u16 bmp8;
    u16 bmpA;
    u16 bmpC;
} MbParentState;

typedef struct {
    u8 pad0[0x1];
    u8 favColor;
    u8 pad2[0x2];
    u16 name[10];
    u16 nameLen;
    u8 pad1a[0x3a];
} OSOwnerInfo;

typedef struct {
    u8 iconChar : 4;
    u8 reserved : 4;
    u8 nameLen;
    u16 name[10];
} MBUserInfo;

typedef struct {
    u16 apiid;
    u16 errcode;
    u16 state;
} WMCb7e;

typedef struct {
    const char *path;
} MbRegInfo;

extern u16 g_WhCommTgidAlt;
extern WhCommCtx *g_WhCommCtx;
extern u16 g_WhCommTgid;
extern s32 g_WhCommMpSendPending;
extern s32 g_WhCommMpSendBusy;
extern s32 g_WhCommMpTimeoutFrames;
extern s32 g_WbtDownloadBuf;
extern s32 g_WhCommFoundParentCount;
extern s32 g_WbtDownloadSize;
extern s32 g_WbtDownloadStatus;
extern s32 g_WhCommDisconnectFlag;
extern u8 g_WhCommSendPacketHdr[0x200];
extern void MIi_CpuClear32(u32 val, void *dst, u32 size);
extern s32 WH_GetCurrentAid(void);
extern int WH_End(void);
extern void WH_Finalize(void);
extern void WH_Reset(void);
extern void WH_SetReceiver(void *cb);
extern int WH_ParentConnect(s32 a0, u16 tgid, u16 ch);
extern s32 WH_Initialize(void);
extern u16 WH_GetMeasureChannel(void);
extern int WH_StartMeasureChannel(void);
extern s32 WH_GetSystemState(void);
extern void WH_SetGgid(u32 ggid);
void WhComm_StepMpSend(s32 a0);
void WhComm_OnMpRecv(u16 aid, void *data, u16 len);
void WhComm_DefaultIndCallback(void);
s32 WhComm_GetLinkLevel(void);
void WhComm_StepDataSharing(WhCommCtx *ctx);
void WhComm_UpdateWbtDownload(WhCommCtx *ctx);
void WhComm_UpdateDownloadPlay(WhCommCtx *ctx);
void WhComm_UpdateMultiCardChild(WhCommCtx *ctx);
void WhComm_UpdateMultiCardParent(WhCommCtx *ctx);
void WhComm_UpdateMultiCard(WhCommCtx *ctx);
void WhComm_InitTgidFromRtc(void);
void WhComm_ResetSession(WhCommCtx *ctx, s32 mode);
void WhComm_SetMode(WhCommCtx *ctx, s32 mode);
extern s32 WH_StartScan(void *callback, const void *macAddr, u16 channel);
extern s32 WH_ChildConnect(s32 mode, const void *bssDesc);
extern s32 WH_EndScan(void);
void WhComm_OnParentFound(const void *arg);
extern u32 data_020c7a88;
extern MbDesc g_WhCommBssDescList;
void WhComm_UpdateDownloadPlayChild(WhCommCtx *ctx);
void WhComm_UpdateDownloadPlayParent(WhCommCtx *ctx);
extern GameReg data_020c7a90;
extern GameReg data_020c7aac;
extern u32 data_020c7ac8;
extern s32 WM_ReadStatus(void *statusBuf);
extern s32 WBT_InitChild(void *cb);
extern void MB_ReadMultiBootParentBssDesc(void *dst, u16 f4c, u16 f4e, s32 flag4, s32 flag8);
extern void WH_SetJudgeAcceptFunc(void *cb);
extern u32 MBP_GetChildBmp(s32 idx);
extern s32 MBP_GetState(void);
extern void MBP_Cancel(void);
extern void MBP_StartRebootAll(void);
extern s32 MBP_IsBootableAll(void);
extern void MBP_StartDownloadAll(void);
extern void MBP_Start(void *reg, s32 a1);
extern void MBP_Init(u32 a0, u32 a1);
void WbtClient_WmCallback(void *arg);
void WbtClient_OnMpRecv(u16 aid, void *data, u16 len);
s32 WhComm_JudgeAcceptChild(const u8 *bssDesc);
extern void Wc_EnableSsidCheck(void);
extern void Wc_SetEventCallback(void (*cb)(void *));
extern void Wc_SetMpReceiveCallback(void (*cb)(u16, void *, u16));
extern s32 Wc_GetStatus(void);
extern void Wc_End(void);
extern void Wc_StartChild(void);
extern void Wc_Finish(void);
extern s32 Wc_Init(void *a0, s32 a1, s32 a2, s32 a3);
extern s32 WbtClient_GetStatus(void);
extern void WbtClient_Callback(void);
extern void WbtClient_StopDownload(void);
extern u8 g_WhCommRecvPacketBuf[];
extern u8 g_WhCommSendPayload[];
extern void Text_ConvertUtf16ToUtf8(const void *src, s32 len, void *dst);
extern s32 WH_StepDS(const void *src);
extern const void *WH_GetSharedDataAdr(u16 aid);
extern u32 WH_GetBitmap(void);
extern s32 WH_GetLinkLevel(void);
extern const u8 *MBP_GetChildInfo(u16 aid);
u32 WhComm_GetConnectedBitmap(void *arg);
extern void *g_MbpFileBuf;
extern void *g_MbpWorkBuf;
extern MbParentState g_MbpState;
extern void (*g_WhCommMpRecvCallback)(u16 aid, void *data, u16 len);
extern void OS_GetOwnerInfo(OSOwnerInfo *info);
extern void WBT_MpChildRecvHook(void *buf, u16 len);
extern u32 WBT_MpChildSendHook(void *buf, u32 size);
extern void WBT_SetOwnAid(u16 aid);
extern BOOL MB_RegisterFile(MbRegInfo *info, void *buf);
extern BOOL MB_ReadSegment(void *file, void *buf, u32 size);
extern int MB_Init(void *buf, MBUserInfo *user, u32 ggid, u32 tgid, u32 arg4);
extern int WH_SendData(void *buf, u16 size, void (*cb)(void));
extern int WH_GetLastError(void);
extern int MBP_GetChildAidByMac(const u8 *mac);
extern int MBP_GetChildState(u16 aid);
extern void MBP_ChangeState(u16 st);
extern void MBP_StateCallback(void *arg);
extern void Wc_SendData(const void *data, u16 size);
extern u16 Wc_GetAid(void);
extern void WbtClient_StartDownload(int a, int b);
extern BOOL MBP_RegistFile(MbRegInfo *info);
void WbtClient_SendNextPacket(void);
void WhComm_OnMpSendDone(void);

/* --- wh_comm_fsm_and_countdown_render.c --- */
static inline s32 wh_is_active(WhCommCtx *c) {
    return c->mode != 0;
}

void CountdownScene_RenderSprites(WiFiHud *h) {
    s32 anim = Math_MinInt(h->counter / 60, 2);
    if (h->counter > 0) {
        SpriteGroup_SelectSprite(h, 0, 0, anim + 0xd);
        h->pos_x = 0x80000;
        h->pos_y = 0x60000;
        SpriteGroup_SubmitSprite(h);
        SpriteGroup_SelectSprite(h, 1, 0, anim + 0xd);
        h->pos_x = 0x80000;
        h->pos_y = 0x60000;
        SpriteGroup_SubmitSprite(h);
    }
    if ((s32)(g_WhCommCtx->mode != 0) != 0) {
        SpriteGroup_SelectSprite(h, 0, 1, WhComm_GetLinkLevel() + 0x11);
        h->pos_x = 0x10000;
        h->pos_y = 0xb0000;
        SpriteGroup_SubmitSprite(h);
    }
    SpriteGroup_FlushPanel(h, 0);
    SpriteGroup_FlushPanel(h, 1);
}

WhCommCtx *WhComm_Create(WhCommCtx *ctx) {
    WhComm_InitTgidFromRtc();
    return ctx;
}

void WhComm_Init(WhCommCtx *ctx) {
    if (WebNet_IsOnlineActive()) {
        WebNet_SyncWhCommCtx(ctx);
        return;
    }
    WM_SetIndCallback(WhComm_DefaultIndCallback);
    WH_SetGgid(0x00400112);
    ctx->isParent = 1;
    ctx->usingWhBitmap = 0;
    ctx->mode = 0;
    ctx->pktSize = 0;
    ctx->aid = -1;
    ctx->channel = 0xffff;
    ctx->recvMask = 0;
    ctx->startDownloadFlag = 0;
    ctx->abortFlag = 0;
    g_WhCommDisconnectFlag = 0;
    ctx->usingWhBitmap = 0;
    ctx->retryCount = 0;
    g_WhCommFoundParentCount = 0;
    g_WhCommMpRecvCallback = 0;
}

void WhComm_SetMode(WhCommCtx *ctx, s32 mode) {
    if (WebNet_IsOnlineActive()) {
        WebNet_SyncWhCommCtx(ctx);
        return;
    }
    switch (mode) {
    case 1:
    case 2:
    case 3:
    case 4:
    case 5:
        if (ctx->mode == 0) {
            WhComm_ResetSession(ctx, mode);
        }
        break;
    case 0:
        if (ctx->mode != 0) {
            ctx->mode = mode;
            ctx->aid = -1;
            ctx->channel = 0xffff;
            ctx->recvMask = 0;
            ctx->usingWhBitmap = 0;
        }
        break;
    }
}

void WhComm_ResetSession(WhCommCtx *ctx, s32 mode) {
    WhComm_InitTgidFromRtc();
    ctx->step = 0;
    ctx->mode = mode;
    ctx->aid = -1;
    ctx->channel = 0xffff;
    ctx->recvMask = 0;
    ctx->startDownloadFlag = 0;
    ctx->abortFlag = 0;
    g_WhCommDisconnectFlag = 0;
    ctx->usingWhBitmap = 0;
    g_WhCommMpSendPending = 0;
    ctx->retryCount = 0;
    g_WhCommFoundParentCount = 0;
    g_WhCommMpSendBusy = 0;
    g_WhCommMpTimeoutFrames = 0;
    ctx->sendBusy = 0;
    {
        volatile u32 z = 0;
        MIi_CpuClear32(z, g_WhCommSendPacketHdr, 0x200);
    }
    DC_FlushRange(g_WhCommSendPacketHdr, 0x200);
    g_WbtDownloadBuf = 0;
    g_WbtDownloadSize = 0;
    g_WbtDownloadStatus = 0;
}

void WhComm_InitTgidFromRtc(void) {
    SaveTime t;
    if (RTC_GetTime(&t) == 0) {
        g_WhCommTgid = (u16)(t.second + (t.minute << 8));
        g_WhCommTgidAlt = (u16)(t.minute + (t.second << 8));
    }
}

void WhComm_Update(WhCommCtx *ctx) {
    if (WebNet_IsOnlineActive()) {
        WebNet_SyncWhCommCtx(ctx);
        return;
    }
    WhComm_StepDataSharing(ctx);
    switch (ctx->mode) {
    case 0:
        ctx->aid = -1;
        break;
    case 1:
    case 2:
        WhComm_UpdateDownloadPlay(ctx);
        ctx->aid = WH_GetCurrentAid();
        break;
    case 3:
    case 5:
        WhComm_UpdateMultiCard(ctx);
        ctx->aid = WH_GetCurrentAid();
        break;
    case 4:
        WhComm_UpdateWbtDownload(ctx);
        break;
    }
}

void WhComm_UpdateMultiCard(WhCommCtx *ctx) {
    if (ctx->isParent) {
        WhComm_UpdateMultiCardParent(ctx);
    } else {
        WhComm_UpdateMultiCardChild(ctx);
    }
}

void WhComm_UpdateMultiCardParent(WhCommCtx *ctx) {
    switch (ctx->step) {
    case 0:
        if (!WH_Initialize()) {
            g_WhCommDisconnectFlag = 1;
            WhComm_SetMode(ctx, 0);
            return;
        }
        if (ctx->mode == 5) {
            WH_SetReceiver(WhComm_OnMpRecv);
        }
        ctx->step++;
    case 1:
        switch (WH_GetSystemState()) {
        case 1:
            if (g_WhCommDisconnectFlag != 0 || ctx->abortFlag != 0) {
                WH_End();
            } else if (ctx->channel == 0xffff) {
                WH_StartMeasureChannel();
            }
            break;
        case 7:
            ctx->channel = WH_GetMeasureChannel();
            WH_ParentConnect(4, g_WhCommTgid, ctx->channel);
            break;
        case 4:
        case 5:
            if (ctx->abortFlag != 0) {
                WH_Finalize();
            } else if (ctx->mode == 5) {
                WhComm_StepMpSend(1);
            }
            break;
        case 0:
            WhComm_SetMode(ctx, 0);
            break;
        case 9:
        case 10:
            WH_Reset();
            g_WhCommDisconnectFlag = 1;
            break;
        case 3:
            break;
        case 2:
        case 6:
        case 8:
        default:
            OS_Terminate();
            break;
        }
        break;
    }
}

/* --- wh_comm_multicard_child.c --- */
void WhComm_UpdateMultiCardChild(WhCommCtx *ctx) {
    switch (ctx->step) {
        case 0:
            if (!WH_Initialize()) {
                g_WhCommDisconnectFlag = 1;
                WhComm_SetMode(ctx, 0);
                return;
            }
            if (ctx->mode == 5) {
                WH_SetReceiver(WhComm_OnMpRecv);
            }
            {
                s32 cnt = 0;
                while (WH_GetSystemState() != 1) {
                    cnt++;
                    if (cnt >= 0x100000 || WH_GetSystemState() == 9 || WH_GetSystemState() == 10) {
                        g_WhCommDisconnectFlag = 1;
                        WhComm_SetMode(ctx, 0);
                        return;
                    }
                }
            }
            WH_StartScan((void *)WhComm_OnParentFound, &data_020c7a88, 0);
            ctx->step++;
            break;

        case 1:
            switch (WH_GetSystemState()) {
            case 1:
                if (g_WhCommDisconnectFlag != 0 || ctx->abortFlag != 0) {
                    WH_End();
                } else if (ctx->retryCount < 5 && g_WhCommFoundParentCount > 0) {
                    WH_ChildConnect(5, &g_WhCommBssDescList);
                    ctx->retryCount++;
                } else {
                    WH_End();
                }
                break;

            case 2:
                if (ctx->abortFlag != 0 || g_WhCommFoundParentCount > 0) {
                    WH_EndScan();
                }
                break;

            case 4:
            case 5:
                if (ctx->abortFlag != 0) {
                    WH_Finalize();
                } else if (ctx->mode == 5) {
                    WhComm_StepMpSend(0);
                }
                break;

            case 0:
                WhComm_SetMode(ctx, 0);
                break;

            case 8:
                WH_Reset();
                break;

            case 9:
            case 10:
                WH_Reset();
                g_WhCommDisconnectFlag = 1;
                break;

            case 3:
                break;

            default:
                OS_Terminate();
                break;
        }
        break;
    }
}

/* --- wh_comm_update_download_play.c --- */
void WhComm_UpdateDownloadPlay(WhCommCtx *ctx) {
    if (ctx->isParent) {
        WhComm_UpdateDownloadPlayParent(ctx);
    } else {
        WhComm_UpdateDownloadPlayChild(ctx);
    }
}

/* --- wh_comm_download_play.c --- */
void WhComm_UpdateDownloadPlayParent(WhCommCtx *ctx) {
    switch (ctx->step) {
    case 0:
        if (!WH_Initialize()) {
            g_WhCommDisconnectFlag = 1;
            WhComm_SetMode(ctx, 0);
            return;
        }
        ctx->step++;
    case 1:
        switch (WH_GetSystemState()) {
        case 1:
            if (g_WhCommDisconnectFlag == 1) {
                WH_End();
            } else {
                WH_StartMeasureChannel();
            }
            break;
        case 7:
            ctx->channel = WH_GetMeasureChannel();
            ctx->step++;
            break;
        case 0:
            if (g_WhCommDisconnectFlag == 0) {
                ctx->step++;
            } else {
                WhComm_SetMode(ctx, 0);
            }
            break;
        case 9:
        case 10:
            WH_Reset();
            break;
        case 3:
            break;
        case 2:
        case 4:
        case 5:
        case 6:
        case 8:
        default:
            OS_Terminate();
            break;
        }
        break;
    case 2:
        if (ctx->mode == 1) {
            g_WhCommTgid++;
            MBP_Init(data_020c7aac.f14, g_WhCommTgid);
        } else {
            g_WhCommTgidAlt++;
            MBP_Init(data_020c7a90.f14, g_WhCommTgidAlt);
        }
        ctx->step++;
        break;
    case 3:
        switch (MBP_GetState()) {
        case 1:
            if (ctx->abortFlag == 0) {
                if (ctx->mode == 1) {
                    MBP_Start(&data_020c7aac, ctx->channel);
                } else {
                    MBP_Start(&data_020c7a90, ctx->channel);
                }
            }
            break;
        case 2:
            if (ctx->abortFlag != 0) {
                MBP_Cancel();
            } else if ((MBP_GetChildBmp(2) != 0 || MBP_GetChildBmp(3) != 0 || MBP_GetChildBmp(4) != 0) && ctx->startDownloadFlag != 0) {
                MBP_StartDownloadAll();
            }
            break;
        case 3:
            if (ctx->abortFlag != 0) {
                MBP_Cancel();
            } else if (MBP_IsBootableAll() != 0) {
                MBP_StartRebootAll();
            }
            break;
        case 4:
            if (ctx->abortFlag != 0) {
                MBP_Cancel();
            }
            break;
        case 5:
            if (ctx->abortFlag != 0) {
                MBP_Cancel();
            } else {
                ctx->rebootedMask = MBP_GetChildBmp(5);
                ctx->step = 4;
            }
            break;
        case 6:
            break;
        case 7:
            g_WhCommDisconnectFlag = 1;
            MBP_Cancel();
            break;
        case 0:
            switch (WH_GetSystemState()) {
            case 1:
                WH_End();
                break;
            case 0:
                WhComm_SetMode(ctx, 0);
                break;
            case 3:
                break;
            default:
                OS_Terminate();
                break;
            }
            break;
        }
        break;
    case 4:
        WH_SetJudgeAcceptFunc(WhComm_JudgeAcceptChild);
        ctx->usingWhBitmap = 1;
        ctx->step++;
    case 5:
        switch (WH_GetSystemState()) {
        case 1:
            if (g_WhCommDisconnectFlag != 0 || ctx->abortFlag != 0 || ctx->mode == 2) {
                WH_End();
            } else if (ctx->mode == 1) {
                g_WhCommTgid++;
                WH_ParentConnect(4, g_WhCommTgid, ctx->channel);
            } else {
                g_WhCommTgidAlt++;
                WH_ParentConnect(4, g_WhCommTgidAlt, ctx->channel);
            }
            break;
        case 4:
        case 5:
            if (ctx->abortFlag != 0 || ctx->mode == 2) {
                WH_Finalize();
            }
            break;
        case 0:
            WhComm_SetMode(ctx, 0);
            break;
        case 9:
        case 10:
            WH_Reset();
            g_WhCommDisconnectFlag = 1;
            break;
        case 3:
            break;
        case 2:
        case 6:
        case 7:
        case 8:
        default:
            OS_Terminate();
            break;
        }
        break;
    }
}

void WhComm_UpdateDownloadPlayChild(WhCommCtx *ctx) {
    switch (ctx->step) {
    case 0:
        MB_ReadMultiBootParentBssDesc(&g_WhCommBssDescList, 0xc4, 0xc, 0, 0);
        g_WhCommBssDescList.f48++;
        if (!WH_Initialize()) {
            g_WhCommDisconnectFlag = 1;
            WhComm_SetMode(ctx, 0);
            return;
        }
        g_WhCommFoundParentCount++;
        ctx->step++;
    case 1:
        switch (WH_GetSystemState()) {
        case 1:
            if (g_WhCommDisconnectFlag != 0 || ctx->abortFlag != 0) {
                WH_End();
            } else if (ctx->retryCount < 5) {
                WH_ChildConnect(5, &g_WhCommBssDescList);
                ctx->retryCount++;
            } else {
                WH_End();
            }
            break;
        case 4:
        case 5:
            if (ctx->abortFlag != 0 || ctx->mode == 2) {
                WH_Finalize();
            }
            break;
        case 2:
            if (ctx->abortFlag != 0) {
                WH_EndScan();
            }
            break;
        case 8:
            WH_Reset();
            g_WhCommDisconnectFlag = 1;
            break;
        case 0:
            WhComm_SetMode(ctx, 0);
            break;
        case 9:
        case 10:
            WH_Reset();
            g_WhCommDisconnectFlag = 1;
            break;
        case 3:
            break;
        case 6:
        case 7:
        default:
            OS_Terminate();
            break;
        }
        break;
    }
}

void WhComm_UpdateWbtDownload(WhCommCtx *ctx) {
    if (ctx->step == 0) {
        if (!Wc_Init(&data_020c7ac8, 0, 1, 1)) {
            g_WhCommDisconnectFlag = 1;
            WhComm_SetMode(ctx, 0);
        } else {
            Wc_SetEventCallback(WbtClient_WmCallback);
            ctx->step++;
        }
    } else {
        u16 status[0x7b8 / 2];
        WM_ReadStatus(status);
        switch (Wc_GetStatus()) {
        case 0:
            if (g_WhCommDisconnectFlag == 0 && ctx->abortFlag == 0) {
                Wc_EnableSsidCheck();
                WBT_InitChild(WbtClient_Callback);
                Wc_SetMpReceiveCallback(WbtClient_OnMpRecv);
                Wc_StartChild();
            } else {
                Wc_Finish();
                WhComm_SetMode(ctx, 0);
            }
            break;
        case 1:
            g_WhCommDisconnectFlag = 1;
            WbtClient_StopDownload();
            Wc_Finish();
            WhComm_SetMode(ctx, 0);
            break;
        case 2:
            if (g_WhCommDisconnectFlag != 0 || ctx->abortFlag != 0) {
                if (status[0] != 3 && status[0] != 6) {
                    WbtClient_StopDownload();
                    Wc_End();
                }
            }
            break;
        case 3:
            g_WhCommDisconnectFlag = 1;
            WbtClient_StopDownload();
            Wc_End();
            break;
        case 4:
            if (g_WhCommDisconnectFlag != 0 || ctx->abortFlag != 0) {
                if (status[0] != 3 && status[0] != 6) {
                    WbtClient_StopDownload();
                    Wc_End();
                }
            } else {
                g_WbtDownloadStatus = WbtClient_GetStatus();
            }
            break;
        }
    }
}

/* --- wh_comm_data_sharing.c --- */
void WhComm_RequestDownloadBoot(WhCommCtx *ctx) {
    if (ctx->mode == 1 || ctx->mode == 2) {
        ctx->startDownloadFlag = 1;
    }
}

void WhComm_StepDataSharing(WhCommCtx *ctx) {
    s32 st = WH_GetSystemState();
    if (st == 4 || st == 5) {
        if (WH_StepDS(&g_WhCommSendPacketHdr) != 0) {
            u16 aid;
            for (aid = 0; aid < 16; aid++) {
                const void *src = WH_GetSharedDataAdr(aid);
                u8 *dst = &g_WhCommRecvPacketBuf[aid * ctx->pktSize];
                if (src != 0) {
                    MI_CpuCopy8(src, dst, (u32)ctx->pktSize);
                    ctx->recvMask |= (1u << aid);
                } else {
                    ctx->recvMask &= ~(1u << aid);
                }
            }
            ctx->sendBusy = 0;
        } else {
            u16 aid;
            for (aid = 0; aid < 16; aid++) {
                ctx->recvMask &= ~(1u << aid);
            }
            ctx->sendBusy = 1;
        }
    } else {
        u16 aid;
        for (aid = 0; aid < 16; aid++) {
            ctx->recvMask &= ~(1u << aid);
        }
        ctx->sendBusy = 0;
    }
}

u32 WhComm_GetConnectedBitmap(void *arg) {
    WhCommCtx *ctx = (WhCommCtx *)arg;
    if (WebNet_IsOnlineActive()) {
        return (u32)WebNet_GetActiveMask();
    }
    switch (ctx->mode) {
    case 0:
        return 0;
    case 1:
    case 2:
        if (ctx->isParent) {
            if (ctx->usingWhBitmap) {
                return WH_GetBitmap();
            }
            if (ctx->step <= 2) {
                return 0;
            }
            {
                u32 a = MBP_GetChildBmp(4);
                u32 b = MBP_GetChildBmp(2);
                u32 c = MBP_GetChildBmp(3);
                return a | (b | c);
            }
        }
        return WH_GetBitmap();
    case 3:
    case 5:
        return WH_GetBitmap();
    default:
        return 0;
    }
}

s32 WhComm_GetRecvPacket(WhCommCtx *ctx, s32 aid, WhPacketHdr *out_hdr, void *out_payload) {
    if (WebNet_IsOnlineActive()) {
        u32 raw = 0;
        u32 payLen = (ctx && ctx->pktSize > 4) ? (u32)(ctx->pktSize - 4) : 4u;
        if (!WebNet_ReadPeerPacket(aid, &raw, out_payload, payLen)) {
            return 0;
        }
        if (out_hdr != 0) {
            out_hdr->cmd   = raw & 0xFFu;
            out_hdr->flags = (raw >> 8) & 0xFFFFFFu;
        }
        return 1;
    }
    if (ctx->recvMask & (1u << aid)) {
        if (out_hdr != 0) {
            out_hdr->cmd = ((WhPacketHdr *)&g_WhCommRecvPacketBuf[aid * ctx->pktSize])->cmd;
            out_hdr->flags = ((WhPacketHdr *)&g_WhCommRecvPacketBuf[aid * ctx->pktSize])->flags;
        }
        if (out_payload != 0 && ctx->pktSize > 0) {
            MI_CpuCopy8(&g_WhCommRecvPacketBuf[aid * ctx->pktSize + 4], out_payload, (u32)(ctx->pktSize - 4));
        }
        return 1;
    }
    return 0;
}

/* --- wh_comm_set_send_packet.c --- */
void WhComm_SetSendPacket(Unk0207E454Work *work, u8 arg1, const void *arg2) {
    if (WebNet_IsOnlineActive()) {
        u32 payLen = (work && work->unk10 > 4) ? (u32)(work->unk10 - 4) : 0u;
        WebNet_OnLocalSendPacket(arg1, arg2, payLen);
        return;
    }
    if (work->unk2E != 0) {
        return;
    }

    ((volatile Unk020DF7E0 *)&g_WhCommSendPacketHdr)->f0 = arg1;
    ((volatile Unk020DF7E0 *)&g_WhCommSendPacketHdr)->f1 = WhComm_GetConnectedBitmap(work);

    if (arg2 != 0) {
        MI_CpuCopy8(arg2, g_WhCommSendPayload, work->unk10 - 4);
    }
}

/* --- wh_comm_link_and_peer_info.c --- */
s32 WhComm_GetChildNameUtf8(void *unused, s32 id, void *dst, s32 max_len) {
    const u8 *p = MBP_GetChildInfo((u16)id);
    s32 len;
    if (p == 0) {
        return -1;
    }
    len = Math_MinInt(p[1], max_len);
    Text_ConvertUtf16ToUtf8(p + 2, len, dst);
    return len;
}

s32 WhComm_GetLinkLevel(void) {
    if (WebNet_IsOnlineActive()) {
        return (s32)WebNet_GetLinkLevel();
    }
    return WH_GetLinkLevel();
}

void WhComm_DefaultIndCallback(void) {
}

/* --- wh_comm_on_parent_found.c --- */
void WhComm_OnParentFound(const void *arg) {
    const Entry7E *src = (const Entry7E *)arg;
    s32 count = g_WhCommFoundParentCount;
    Entry7E *entries = (Entry7E *)&g_WhCommBssDescList;
    s32 match;
    s32 i;

    if (count >= 3) {
        return;
    }

    for (i = 0; i < count; i++) {
        s32 j;
        match = 1;
        for (j = 0; j < 6; j++) {
            if (entries->f_04.b[j] != src->f_04.b[j]) {
                match = 0;
                break;
            }
        }
        if (match) {
            return;
        }
    }

    g_WhCommFoundParentCount++;
    {
        Entry7E *dst = &((Entry7E *)&g_WhCommBssDescList)[count];
        dst->f_00 = src->f_00;
        dst->f_02 = src->f_02;
        dst->f_04 = src->f_04;
        dst->f_0a = src->f_0a;
        dst->f_0c = src->f_0c;
        dst->f_2c = src->f_2c;
        dst->f_2e = src->f_2e;
        dst->f_32 = src->f_32;
        dst->f_34 = src->f_34;
        dst->f_36 = src->f_36;
        dst->f_38 = src->f_38;
        dst->f_3a = src->f_3a;
        dst->f_3c = src->f_3c;
        dst->f_3e = src->f_3e;
        dst->f_40 = src->f_40;
    }
}

/* --- wh_comm_mp_and_wbt_hooks.c --- */
BOOL WhComm_JudgeAcceptChild(const u8 *bssDesc) {
    return MBP_GetChildAidByMac(bssDesc + 0xa) != 0;
}

void WhComm_OnMpRecv(u16 aid, void *data, u16 len) {
    MI_CpuCopy8(data, g_WhCommRecvPacketBuf, len);
    if (g_WhCommMpRecvCallback != 0) {
        g_WhCommMpRecvCallback(aid, g_WhCommRecvPacketBuf, len);
    }
}

void WbtClient_OnMpRecv(u16 aid, void *data, u16 len) {
    (void)aid;
    if (data != 0) {
        WBT_MpChildRecvHook(data, len);
    }
}

void WhComm_StepMpSend(int mode) {
    if (g_WhCommMpSendBusy == 0 && g_WhCommMpSendPending != 0) {
        DC_FlushRange(g_WhCommSendPacketHdr, (mode != 0) ? 0xc4 : 0xc);
        g_WhCommMpSendBusy = 1;
        g_WhCommMpTimeoutFrames = 0;
        g_WhCommMpSendPending = 0;
    } else if (WH_GetLastError() == 0xa) {
        if (g_WhCommMpTimeoutFrames >= 0xf0) {
            g_WhCommDisconnectFlag = 1;
        }
        g_WhCommMpTimeoutFrames++;
    } else {
        g_WhCommMpTimeoutFrames = 0;
    }
    WH_SendData(g_WhCommSendPacketHdr, (u16)((mode != 0) ? 0xc4 : 0xc), WhComm_OnMpSendDone);
}

void WhComm_OnMpSendDone(void) {
    g_WhCommMpSendBusy = 0;
}

void WbtClient_WmCallback(void *arg) {
    WMCb7e *cb = (WMCb7e *)arg;
    int st = Wc_GetStatus();
    switch (cb->apiid) {
    case 0xe:
        if (cb->state == 0xa && st == 4 && g_WbtDownloadStatus != 1) {
            WBT_SetOwnAid(Wc_GetAid());
            WbtClient_StartDownload(g_WbtDownloadBuf, g_WbtDownloadSize);
            WbtClient_SendNextPacket();
        }
        break;
    case 0xf:
        if (st == 4) {
            WbtClient_SendNextPacket();
        }
        break;
    }
}

void WbtClient_SendNextPacket(void) {
    u16 size = (u16)WBT_MpChildSendHook(g_WhCommSendPacketHdr, 0x20);
    Wc_SendData(g_WhCommSendPacketHdr, size);
}
