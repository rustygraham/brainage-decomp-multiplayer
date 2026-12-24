#ifndef BRAINAGE_WEB_NET_H
#define BRAINAGE_WEB_NET_H

/* Virtual WhComm online multiplayer transport & native 16-player scoreboard
 * for Brain Age Multiplayer (Version 2).
 *
 * Strictly clean-room C: bridges JS/WebSocket room state directly into the
 * authentic game's 8-byte WhComm data-sharing seam (cmd 0/2/3/4) without
 * emulating low-level DS Wi-Fi MAC/MultiBoot state machines.
 */

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define WEB_NET_MAX_PLAYERS 16
#define WEB_NET_SCORE_DNF   0xFFFEu
#define WEB_NET_SCORE_LEFT  0xFFFFu

typedef enum WebNetPlayerStatus {
    WEB_NET_STATUS_RACING   = 0,
    WEB_NET_STATUS_FINISHED = 1,
    WEB_NET_STATUS_DNF      = 2,
    WEB_NET_STATUS_LEFT     = 3
} WebNetPlayerStatus;

typedef struct WebNetPlayer {
    char     name[16];     /* UTF-8 display name (up to 10 visible chars + NUL) */
    uint8_t  favColor;     /* 0..15 DS favorite color */
    uint8_t  present;      /* 0 or 1 */
    uint8_t  ready;        /* 0 or 1 */
    uint8_t  solved;       /* 0..100 current solved count */
    uint16_t finishFrames; /* 0..0x8c9f real, 0xfffe=DNF, 0xffff=LEFT */
    uint8_t  status;       /* WebNetPlayerStatus */
    uint8_t  reserved;
} WebNetPlayer;

typedef struct WebNetState {
    int          onlineActive;
    uint16_t     myAid;
    uint16_t     activeMask;
    uint32_t     matchSeed;
    int32_t      questionCount;
    uint8_t      linkLevel;
    uint8_t      localSendBuf[8];
    uint32_t     localSendSeq;
    uint8_t      peerRecvBuf[WEB_NET_MAX_PLAYERS][8];
    WebNetPlayer roster[WEB_NET_MAX_PLAYERS];
    int32_t      dnfGraceSec;
    uint32_t     rosterVersion;
    /* Live public queue counts polled on SCENE_WIRELESS_MENU (0x08) */
    int          queueOnline;      /* -1=loading, 0=offline, 1=online */
    int          queueWaiting[3];  /* [0]=calc30, [1]=calc50, [2]=calc100 */
    uint32_t     queueVersion;
    /* Owner info override for OS_GetOwnerInfo */
    int          ownerInfoCustom;
    uint16_t     ownerNameUtf16[11];
    uint16_t     ownerNameLen;
    uint8_t      ownerFavColor;
} WebNetState;

extern int32_t g_VsQuestionCount;

/* Lifecycle & configuration */
void     WebNet_Reset(void);
int      WebNet_IsOnlineActive(void);
void     WebNet_SetOnlineMode(int enabled);
void     WebNet_SetOwnerInfo(const char *nameUtf8, int favColor);
void     WebNet_FillOwnerInfo(void *info_ptr);
void     WebNet_SetVsQuestionCount(int count);

/* Match entry & exit */
void     WebNet_EnterVsMatch(int myAid, int activeMask, uint32_t matchSeed, int questionCount, int isLeftHanded);
void     WebNet_LeaveMatch(void);

/* Packet & roster exchange */
void     WebNet_SetPeerPacket(int aid, int cmd, int flags, uint32_t payload);
uint32_t WebNet_GetLocalPacketSeq(void);
int      WebNet_GetLocalPacketCmd(void);
uint32_t WebNet_GetLocalPacketPayload(void);
void     WebNet_SetLinkLevel(int level);
int      WebNet_GetLinkLevel(void);
uint16_t WebNet_GetMyAid(void);
uint16_t WebNet_GetActiveMask(void);
uint32_t WebNet_GetMatchSeed(void);
void     WebNet_SetRosterEntry(int aid, const char *nameUtf8, int favColor,
                               int present, int ready, int solved,
                               int finishFrames, int status);
void     WebNet_ClearRoster(void);
const WebNetPlayer *WebNet_GetRosterSlot(int aid);
void     WebNet_SetDnfGrace(int secondsRemaining);
void     WebNet_SetQueueCounts(int onlineOk, int wait30, int wait50, int wait100);
void     WebNet_GetQueueCounts(int *outOnline, int outWait[3], uint32_t *outVersion);

/* WhComm hooks (invoked by src/decomp/game/wh_comm.c when onlineActive != 0) */
void     WebNet_SyncWhCommCtx(void *ctx_ptr);
void     WebNet_OnLocalSendPacket(uint8_t cmd, const void *payload, uint32_t payloadLen);
int      WebNet_ReadPeerPacket(int aid, uint32_t *out_hdr_raw, void *out_payload, uint32_t payloadLen);

/* Native 16-player post-match scoreboard on SCENE_RESULT (Main / Left screen) */
void     WebNetScoreboard_Init(void);
void     WebNetScoreboard_Update(int touchFlipTriggered, uint16_t padTriggered, int allFinished);
void     WebNetScoreboard_Destroy(void);
int      WebNetScoreboard_GetPage(void);
int      WebNetScoreboard_GetTotalPages(void);

/* Test / diagnostic inspection helpers */
int      WebNet_GetCalcQuestionCount(void);
int      WebNet_GetCalcProblemEncoded(int idx);
int      WebNet_GetVsResultRank(void);
int      WebNet_GetVsResultPlayerCount(void);

#ifdef __cplusplus
}
#endif

#endif /* BRAINAGE_WEB_NET_H */
