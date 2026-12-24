#include "game/wireless.h"
#include "game/engine.h"
#include "sdk/nitro.h"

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

typedef struct OwnerInfo {
    u8 pad0[1];
    u8 favColor;
    u8 pad1[2];
    u16 name[10];
    u16 nameLen;
    u8 pad2[0x3a];
} OwnerInfo;

typedef struct MbChildEntry {
    MbpUserInfo user;
    u8 mac[6];
    u16 aid;
} MbChildEntry;

extern void *g_MbpFileBuf;
extern void *g_MbpWorkBuf;
extern MbpState g_MbpState;
extern void OS_GetOwnerInfo(OwnerInfo *info);
extern s32 MB_RegisterFile(const void *reg, void *buf);
extern s32 MB_ReadSegment(void *file, void *buf, u32 size);
extern s32 MB_Init(void *buf, const MbpUserInfo *user, u32 a2, u32 a3, s32 a4);
extern s32 MBP_GetChildState(u16 aid);
extern void MBP_ChangeState(s32 st);
void MBP_StateCallback(u16 aid, u32 status, void *arg);
s32 MBP_RegistFile(const char **reg);
extern MbChildEntry g_MbpChildEntries[15];
extern u16 MBP_GetState(void);
void MBP_KickChild(u16 aid);
void MBP_AcceptChild(u16 aid);
extern const MbpUserInfo *MB_CommGetChildUser(u16 aid);
void MBP_StartDownload(u16 aid);

/* --- mbp_init_and_start.c --- */
static inline void clear_aid_bits(u16 aid) {
    u16 mask = (u16)~(1 << aid);
    u32 ime = OS_DisableInterrupts();
    g_MbpState.connectChildBmp &= mask;
    g_MbpState.requestChildBmp &= mask;
    g_MbpState.entryChildBmp &= mask;
    g_MbpState.downloadChildBmp &= mask;
    g_MbpState.bootableChildBmp &= mask;
    g_MbpState.rebootChildBmp &= mask;
    OS_RestoreInterrupts(ime);
    MB_DisconnectChild(aid);
}

void MBP_Init(u32 a0, u32 a1) {
    MbpUserInfo user;
    OwnerInfo info;
    OS_GetOwnerInfo(&info);
    user.favColor = info.favColor;
    user.nameLen = (u8)info.nameLen;
    MI_CpuCopy8(info.name, user.name, info.nameLen * 2);
    user.playerNo = 0;
    {
        MbpState zero = {0, 0, 0, 0, 0, 0, 0};
        g_MbpState.state = zero.state;
        g_MbpState.connectChildBmp = zero.connectChildBmp;
        g_MbpState.requestChildBmp = zero.requestChildBmp;
        g_MbpState.entryChildBmp = zero.entryChildBmp;
        g_MbpState.downloadChildBmp = zero.downloadChildBmp;
        g_MbpState.bootableChildBmp = zero.bootableChildBmp;
        g_MbpState.rebootChildBmp = zero.rebootChildBmp;
    }
    g_MbpWorkBuf = AppHeap_Alloc(0xa900, 0);
    if (MB_Init(g_MbpWorkBuf, &user, a0, a1, 2) != 0) {
        OS_Terminate();
    }
    MB_SetParentCommParam(0x100, 0xf);
    MB_CommSetChildStateCallback(MBP_StateCallback);
    MBP_ChangeState(1);
}

void MBP_Start(const char **reg, s32 a1) {
    MBP_ChangeState(2);
    if (MB_StartParentFromIdle(a1) != 0) {
        MBP_ChangeState(7);
        return;
    }
    if (MBP_RegistFile(reg) == 0) {
        OS_Terminate();
    }
}

s32 MBP_RegistFile(const char **reg) {
    u8 file[0x48];
    void *fp;
    s32 ok = 0;
    if (*reg == 0) {
        fp = 0;
    } else {
        FS_InitFile(file);
        if (FS_OpenFile(file, *reg) == 0) {
            return 0;
        }
        fp = file;
    }
    g_MbpFileBuf = AppHeap_Alloc(0x10000, 0);
    if (g_MbpFileBuf != 0) {
        if (MB_ReadSegment(fp, g_MbpFileBuf, 0x10000) != 0) {
            if (MB_RegisterFile(reg, g_MbpFileBuf) != 0) {
                ok = 1;
            }
        }
        if (ok == 0) {
            AppHeap_Free(g_MbpFileBuf);
        }
    }
    if (fp == file) {
        FS_CloseFile(file);
    }
    return ok;
}

/* --- mbp_accept_child.c --- */
void MBP_AcceptChild(u16 aid) {
    if (MB_CommResponseRequest(aid, 1) == 0) {
        clear_aid_bits(aid);
    } else {
        return;
    }
}

/* --- mbp_download_control.c --- */
void MBP_KickChild(u16 aid) {
    if (MB_CommResponseRequest(aid, 0) == 0) {
        clear_aid_bits(aid);
    } else {
        u32 ime = OS_DisableInterrupts();
        g_MbpState.requestChildBmp &= ~(1 << aid);
        g_MbpState.connectChildBmp &= ~(1 << aid);
        OS_RestoreInterrupts(ime);
    }
}

void MBP_StartDownload(u16 aid) {
    if (MB_CommResponseRequest(aid, 2) == 0) {
        clear_aid_bits(aid);
    } else {
        u32 ime = OS_DisableInterrupts();
        g_MbpState.entryChildBmp &= ~(1 << aid);
        g_MbpState.downloadChildBmp |= (1 << aid);
        OS_RestoreInterrupts(ime);
    }
}

void MBP_StartDownloadAll(void) {
    u16 aid;
    MBP_ChangeState(3);
    for (aid = 1; aid < 16; aid++) {
        if (g_MbpState.connectChildBmp & (1 << aid)) {
            if (MBP_GetChildState(aid) == 1) {
                clear_aid_bits(aid);
            }
        }
    }
}

s32 MBP_IsBootableAll(void) {
    u16 aid;
    if (g_MbpState.connectChildBmp == 0) {
        return 0;
    }
    for (aid = 1; aid < 16; aid++) {
        if (g_MbpState.connectChildBmp & (1 << aid)) {
            if (MB_CommIsBootable(aid) == 0) {
                return 0;
            }
        }
    }
    return 1;
}

/* --- mbp_reboot_all.c --- */
void MBP_StartRebootAll(void) {
    u16 aid;
    u16 alive = 0;

    for (aid = 1; aid < 16; aid++) {
        if (g_MbpState.bootableChildBmp & (1 << aid)) {
            if (MB_CommResponseRequest(aid, 3) == 0) {
                clear_aid_bits(aid);
            } else {
                alive |= 1 << aid;
            }
        }
    }

    if (alive == 0) {
        MBP_ChangeState(7);
    } else {
        MBP_ChangeState(4);
    }
}

/* --- mbp_state_and_cancel.c --- */
void MBP_Cancel(void) {
    MBP_ChangeState(6);
    MB_EndToIdle();
}

void MBP_StateCallback(u16 aid, u32 status, void *arg) {
    switch (status) {
    case 1:
    case 4:
    case 5:
    case 6:
    case 8:
    case 11:
        break;
    case 2:
        if (MBP_GetState() == 2) {
            u32 ime = OS_DisableInterrupts();
            g_MbpState.connectChildBmp |= (1 << aid);
            OS_RestoreInterrupts(ime);
            g_MbpChildEntries[aid - 1].mac[0] = ((u8 *)arg)[0xa];
            g_MbpChildEntries[aid - 1].mac[1] = ((u8 *)arg)[0xb];
            g_MbpChildEntries[aid - 1].mac[2] = ((u8 *)arg)[0xc];
            g_MbpChildEntries[aid - 1].mac[3] = ((u8 *)arg)[0xd];
            g_MbpChildEntries[aid - 1].mac[4] = ((u8 *)arg)[0xe];
            g_MbpChildEntries[aid - 1].mac[5] = ((u8 *)arg)[0xf];
            g_MbpChildEntries[aid - 1].aid = aid;
        }
        break;
    case 3:
        if (MBP_GetChildState(aid) != 6) {
            u16 mask = (u16)~(1 << aid);
            u32 ime = OS_DisableInterrupts();
            g_MbpState.connectChildBmp &= mask;
            g_MbpState.requestChildBmp &= mask;
            g_MbpState.entryChildBmp &= mask;
            g_MbpState.downloadChildBmp &= mask;
            g_MbpState.bootableChildBmp &= mask;
            g_MbpState.rebootChildBmp &= mask;
            OS_RestoreInterrupts(ime);
        }
        break;
    case 10:
        if (MBP_GetState() != 2) {
            MBP_KickChild(aid);
        } else {
            const MbpUserInfo *u;
            g_MbpState.requestChildBmp |= (1 << aid);
            MBP_AcceptChild(aid);
            u = MB_CommGetChildUser(aid);
            if (u != 0) {
                MI_CpuCopy8(u, &g_MbpChildEntries[aid - 1].user, sizeof(MbpUserInfo));
            }
        }
        break;
    case 14:
        g_MbpState.requestChildBmp &= ~(1 << aid);
        g_MbpState.entryChildBmp |= (1 << aid);
        MBP_StartDownload(aid);
        break;
    case 7:
        g_MbpState.downloadChildBmp &= ~(1 << aid);
        g_MbpState.bootableChildBmp |= (1 << aid);
        break;
    case 9:
        g_MbpState.rebootChildBmp |= (1 << aid);
        g_MbpState.bootableChildBmp &= ~(1 << aid);
        if (g_MbpState.connectChildBmp == g_MbpState.rebootChildBmp) {
            MB_EndToIdle();
        }
        break;
    case 12:
        if (MBP_GetState() == 4) {
            MBP_ChangeState(5);
        } else {
            MBP_ChangeState(0);
        }
        if (g_MbpFileBuf != 0) {
            AppHeap_Free(g_MbpFileBuf);
            g_MbpFileBuf = 0;
        }
        if (g_MbpWorkBuf != 0) {
            AppHeap_Free(g_MbpWorkBuf);
            g_MbpWorkBuf = 0;
        }
        break;
    case 13:
        switch (*(u16 *)arg) {
        case 1:
        case 2:
        case 9:
            MBP_ChangeState(7);
            break;
        case 8:
            break;
        }
        break;
    case 0:
    default:
        OS_Terminate();
        break;
    }
}
