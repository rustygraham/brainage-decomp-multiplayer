#ifndef BRAINAGE_WEB_LOBBY_H
#define BRAINAGE_WEB_LOBBY_H

#include <stdint.h>

/* 100% Game-Native DS Online Lobby inside SCENE_WIRELESS_VS_HOST (0x09).
 *
 * Renders all lobby views (Mode Select, 4-char Join Code Keypad, 10-char Name
 * Keypad, and 16-player Waiting Room) directly on the DS Main & Sub screens
 * using the user's loaded general_eu_14.NFTR font, DS palettes, and clean-room
 * 4bpp procedural button frames. Communicates with web/net.js exclusively via
 * an invisible WASM<->JS action queue and state sync API.
 */

#ifdef __cplusplus
extern "C" {
#endif

/* Sub-states inside SCENE_WIRELESS_VS_HOST (0x09) */
#define LOBBY_SUB_MODE_SELECT   0
#define LOBBY_SUB_ENTER_CODE    1
#define LOBBY_SUB_EDIT_NAME     2
#define LOBBY_SUB_WAITING_ROOM  3

/* Synced network phase pushed from web/net.js */
#define LOBBY_NET_IDLE          0
#define LOBBY_NET_CONNECTING    1
#define LOBBY_NET_WAITING       2
#define LOBBY_NET_COUNTDOWN     3
#define LOBBY_NET_RACING        4
#define LOBBY_NET_RESULTS       5
#define LOBBY_NET_ERROR         6

/* Outbound WASM -> JS action codes */
#define LOBBY_ACT_NONE          0
#define LOBBY_ACT_JOIN_PUBLIC   1
#define LOBBY_ACT_CREATE_PRIV   2
#define LOBBY_ACT_JOIN_PRIV     3
#define LOBBY_ACT_SET_READY     4
#define LOBBY_ACT_HOST_START    5
#define LOBBY_ACT_COPY_LINK     6
#define LOBBY_ACT_SET_NAME      7
#define LOBBY_ACT_PLAY_AGAIN    8
#define LOBBY_ACT_LEAVE         9
#define LOBBY_ACT_MINIMIZE_BG   10

/* Lifecycle hooks called from SCENE_WIRELESS_VS_HOST (0x09) */
void WebLobby_ResetAll(void);
void WebLobby_Init(void *docDialogPtr);
void WebLobby_Destroy(void);
/* Returns target scene ID (>0) if scene should exit (e.g., SCENE_WIRELESS_MENU), else 0. */
int  WebLobby_Update(void *docDialogPtr);

/* Speech-bubble text provider for DocDialog message 0xd7 on LOBBY_SUB_MODE_SELECT */
const char *WebLobby_GetModeSelectMsg(void);

/* Result-screen hooks (Play Again / Leave) */
void WebLobby_OnPlayAgainFromResult(void);
void WebLobby_OnLeaveFromResult(void);

/* WASM <-> JS bridge functions (exported in web_main.c) */
int         WebLobby_PollAction(void);
const char *WebLobby_GetActionArg(void);
void        WebLobby_SyncState(int netPhase, const char *roomCode, int isPrivate,
                               int isHost, int myAid, int playerCount,
                               int countdownSec, int rttMs, const char *statusMsg);
void        WebLobby_NotifyCopied(void);
void        WebLobby_SetPlayerName(const char *nameUtf8);
void        WebLobby_OpenInvite(const char *roomCode);
void        WebLobby_EnterWaitingRoom(int isLeftHanded);
void        WebLobby_OpenPrivateAction(int action, int questionCount, int isLeftHanded);
void        WebLobby_MinimizeToTitle(void);
void        WebLobby_PlayAlertSfx(int sfxId);
int         WebLobby_WantsKeyboard(void);
void        WebLobby_KeyInput(int keyCode);
int         WebLobby_GetSubState(void);
const char *WebLobby_GetRoomCode(void);

#ifdef __cplusplus
}
#endif

#endif /* BRAINAGE_WEB_LOBBY_H */
