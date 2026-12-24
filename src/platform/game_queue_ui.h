#ifndef BRAINAGE_GAME_QUEUE_UI_H
#define BRAINAGE_GAME_QUEUE_UI_H

/* 100% Game-Native Nintendo DS "Queue Anywhere" Overlay & In-Game Indicator.
 *
 * Pure portable C rendered directly onto the dual 192x256 DS screens using the
 * game's own general_eu_14.NFTR font, authentic DS RGB555 colors, straight-down
 * Brain Age drop shadows, native SDAT SFX, and DS touch + SELECT input.
 *
 * Zero HTML/CSS/DOM dependencies: porting to real Nintendo DS hardware only
 * requires wiring the compact state-sync / action-poll seam below to dswifi.
 */

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/* Background queue phase synced from transport (web/net.js or dswifi) */
#define QUI_PHASE_IDLE        0
#define QUI_PHASE_CONNECTING  1
#define QUI_PHASE_QUEUED      2
#define QUI_PHASE_MATCH_FOUND 3
#define QUI_PHASE_MISSED      4
#define QUI_PHASE_ERROR       5

/* Outbound game -> transport action codes */
#define QUI_ACT_NONE          0
#define QUI_ACT_QUEUE_BG      1 /* arg: "calc30" | "calc50" | "calc100" */
#define QUI_ACT_ACCEPT_MATCH  2 /* arg: "" */
#define QUI_ACT_DECLINE_MATCH 3 /* arg: "" */
#define QUI_ACT_OPEN_LOBBY    4 /* arg: "" */
#define QUI_ACT_LEAVE_QUEUE   5 /* arg: "" */
#define QUI_ACT_CREATE_PRIV   6 /* arg: "calc30" | "calc50" | "calc100" */
#define QUI_ACT_JOIN_CODE     7 /* arg: "calc30" | "calc50" | "calc100" */
#define QUI_ACT_SET_NAME      8 /* arg: "<1..10 char name>" */
#define QUI_ACT_CLEAR_MISSED  9 /* arg: "" */
#define QUI_ACT_REFRESH_POLL 10 /* arg: "" */
#define QUI_ACT_SET_TAB_PREF 11 /* arg: "1" (always tab) | "0" (title menu only) */
#define QUI_ACT_SET_TAB_Y    12 /* arg: "<3..227>" persisted right-edge tab Y */

/* Lifecycle & frame hooks */
void GameQueueUi_Reset(void);

/* Called inside App_UpdateFrame() after touch/pad sampling and BEFORE scene update.
 * Returns 1 if the active game scene should pause this frame (overlay modal open). */
int  GameQueueUi_HandleInput(uint16_t *touchX, uint16_t *touchY, uint16_t *touchDown,
                             uint8_t *touchTriggered, uint16_t *padTriggered);

/* Called after ppu2d_render_frame() to composite the DS-native indicator / overlay
 * directly onto the dual 256x192 RGBA8888 framebuffers using DS RGB555 colors. */
void GameQueueUi_CompositeFrame(uint8_t *fbMain, uint8_t *fbSub);

/* Transport <-> C state sync & action queue */
void        GameQueueUi_SyncState(int phase, int questionCount, int playerCount,
                                  int elapsedSec, int autoDeclineSec, int autoDeclineTotalSec,
                                  int matchFoundSeq, int rttMs,
                                  const char *playerName, const char *statusMsg);
void        GameQueueUi_SetTabInGame(int enabled);
int         GameQueueUi_GetTabInGame(void);
void        GameQueueUi_SetTabY(int y);
int         GameQueueUi_GetTabY(void);
int         GameQueueUi_PollAction(void);
const char *GameQueueUi_GetActionArg(void);
int         GameQueueUi_IsOpen(void);
void        GameQueueUi_SetOpen(int open);
int         GameQueueUi_WantsKeyboard(void);
void        GameQueueUi_KeyInput(int keyCode);

/* Diagnostic / E2E inspection helpers (portrait Sub screen coordinates of toggle button) */
int         GameQueueUi_GetAnchorKind(void);
int         GameQueueUi_GetSlidePhase(void);
int         GameQueueUi_GetToggleRect(int *outX, int *outY, int *outW, int *outH);

#ifdef __cplusplus
}
#endif

#endif /* BRAINAGE_GAME_QUEUE_UI_H */
