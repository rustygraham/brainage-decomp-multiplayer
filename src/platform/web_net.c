/* Virtual WhComm Online Transport & Native 16-Player Scoreboard for Brain Age Multiplayer (V2). */

#include "web_net.h"
#include "web_ui.h"
#include "menu_patch.h"
#include "nds_mmio.h"
#include "game/scene_ids.h"
#include "game/wireless.h"
#include "game/calc.h"
#include "game/result_scene.h"
#include <stdio.h>
#include <string.h>

/* ---- Game Globals & Engine Entrypoints ---- */

extern int32_t    g_AppMode;
extern int32_t    g_PlayMode;
extern int32_t    g_CurSceneId;
extern int32_t    g_NextSceneId;
extern int32_t    g_LastGameSceneId;
extern uint8_t    g_IsLeftHanded;
extern int32_t    g_FadeMode;
extern int32_t    g_FadeNextMode;
extern int32_t    g_FadeTimer;
extern WhCommCtx *g_WhCommCtx;
extern int32_t    g_WhCommDisconnectFlag;
extern void      *g_CalcScene;
extern void      *g_ResultScene;

extern void  Rng_Init(uint32_t seed);
extern void  SceneMgr_ChangeScene(int32_t scene);
extern void *AppHeap_AllocObj(uint32_t sz);
extern void  AppHeap_FreeObj(void *p);
extern void *Audio_PlaySfx(int32_t arg);

/* Main BG / TextMgr / MenuBg helpers */
extern void *G2_GetBG0CharPtr(void);
extern void *G2_GetBG0ScrPtr(void);
extern void  GX_LoadBG2Char(const void *src, uint32_t off, uint32_t size);
extern void  GX_LoadBGPltt(const void *src, uint32_t off, uint32_t size);
extern void  Gfx_LoadMainBg2Scr(const void *src, uint32_t off, uint32_t size);
extern void  MenuBg_LoadHeaderBelt(void *cb0, uint32_t off0, void *cb1, uint32_t off1,
                                   int idx, int col, void *cb2, int mode, int flag);
extern void *TextMgr_Create(void *m, int32_t a1, int32_t a2, int32_t a3,
                            int32_t b1, int32_t b2, int32_t b3,
                            int32_t c1, int32_t c2, const char *path);
extern void *TextMgr_Destroy(void *m);
extern void  TextMgr_LoadPalette(int32_t is_main, int32_t pal_idx, int32_t has_red,
                                 int32_t mode, int32_t is_bg);
extern void  TextMgr_ClearWindow(void *m, int32_t is_main, int32_t is_bg);
extern void  TextMgr_DrawString(void *m, int32_t is_main, const void *str,
                                int32_t x, int32_t y, int32_t a5,
                                int32_t is_bg, int32_t flags, int32_t cx, int32_t cy);

/* ---- State ---- */

int32_t g_VsQuestionCount = 30;
static WebNetState g_net;

static inline uint32_t rd32_le(const uint8_t *p) {
    return (uint32_t)p[0]
         | ((uint32_t)p[1] << 8)
         | ((uint32_t)p[2] << 16)
         | ((uint32_t)p[3] << 24);
}

static inline void wr32_le(uint8_t *p, uint32_t v) {
    p[0] = (uint8_t)(v & 0xFFu);
    p[1] = (uint8_t)((v >> 8) & 0xFFu);
    p[2] = (uint8_t)((v >> 16) & 0xFFu);
    p[3] = (uint8_t)((v >> 24) & 0xFFu);
}

static void copy_name_utf8(char dst[16], const char *src, int fallbackAid) {
    if (!src || src[0] == '\0') {
        snprintf(dst, 16, "Player %d", fallbackAid + 1);
        return;
    }
    int n = 0;
    while (src[n] != '\0' && n < 15) {
        dst[n] = src[n];
        n++;
    }
    dst[n] = '\0';
}

/* ---- Core API ---- */

static int g_vsPrevLeftHandedValid = 0;
static uint8_t g_vsPrevLeftHanded = 0;

void WebNet_Reset(void) {
    int i;
    memset(&g_net, 0, sizeof(g_net));
    g_vsPrevLeftHandedValid = 0;
    g_vsPrevLeftHanded = 0;
    g_net.questionCount = 30;
    g_net.linkLevel = 3;
    g_net.dnfGraceSec = -1;
    g_net.queueOnline = -1;
    g_net.queueVersion = 1;
    g_net.ownerFavColor = 2; /* Blue */
    g_VsQuestionCount = 30;
    for (i = 0; i < WEB_NET_MAX_PLAYERS; i++) {
        snprintf(g_net.roster[i].name, sizeof(g_net.roster[i].name), "Player %d", i + 1);
        g_net.roster[i].favColor = (uint8_t)(i & 15);
    }
}

int WebNet_IsOnlineActive(void) {
    return g_net.onlineActive != 0 ? 1 : 0;
}

void WebNet_SetOnlineMode(int enabled) {
    g_net.onlineActive = enabled ? 1 : 0;
    if (!g_net.onlineActive) {
        g_net.dnfGraceSec = -1;
        g_WhCommDisconnectFlag = 0;
        if (g_WhCommCtx) {
            g_WhCommCtx->mode = 0;
            g_WhCommCtx->aid = -1;
            g_WhCommCtx->abortFlag = 0;
            g_WhCommCtx->recvMask = 0;
            g_WhCommCtx->usingWhBitmap = 0;
        }
    }
}

void WebNet_SetOwnerInfo(const char *nameUtf8, int favColor) {
    uint16_t len = 0;
    const uint8_t *p = (const uint8_t *)nameUtf8;
    memset(g_net.ownerNameUtf16, 0, sizeof(g_net.ownerNameUtf16));
    if (p) {
        while (*p && len < 10) {
            uint32_t cp = *p++;
            if ((cp & 0xE0u) == 0xC0u && p[0]) {
                cp = ((cp & 0x1Fu) << 6) | (uint32_t)(*p++ & 0x3Fu);
            } else if ((cp & 0xF0u) == 0xE0u && p[0] && p[1]) {
                uint32_t b1 = *p++;
                uint32_t b2 = *p++;
                cp = ((cp & 0x0Fu) << 12) | ((b1 & 0x3Fu) << 6) | (b2 & 0x3Fu);
            }
            if (cp > 0xFFFFu) cp = '?';
            g_net.ownerNameUtf16[len++] = (uint16_t)cp;
        }
    }
    if (len == 0) {
        const char *def = "Player";
        for (len = 0; def[len] != '\0'; len++) {
            g_net.ownerNameUtf16[len] = (uint16_t)def[len];
        }
    }
    g_net.ownerNameLen = len;
    g_net.ownerFavColor = (uint8_t)(favColor & 0x0F);
    g_net.ownerInfoCustom = 1;
}

void WebNet_FillOwnerInfo(void *info_ptr) {
    uint8_t *p = (uint8_t *)info_ptr;
    int i;
    if (!p) return;
    memset(p, 0, 0x54);
    p[0] = 1; /* English */
    p[1] = g_net.ownerInfoCustom ? g_net.ownerFavColor : 2;
    p[2] = 1; /* Jan */
    p[3] = 1; /* 1st */
    if (g_net.ownerInfoCustom) {
        for (i = 0; i < (int)g_net.ownerNameLen && i < 10; i++) {
            uint16_t c = g_net.ownerNameUtf16[i];
            p[4 + i * 2]     = (uint8_t)(c & 0xFFu);
            p[4 + i * 2 + 1] = (uint8_t)((c >> 8) & 0xFFu);
        }
        p[0x1A] = (uint8_t)(g_net.ownerNameLen & 0xFFu);
        p[0x1B] = (uint8_t)((g_net.ownerNameLen >> 8) & 0xFFu);
    } else {
        p[4] = 'P'; p[6] = 'l'; p[8] = 'a'; p[10] = 'y'; p[12] = 'e'; p[14] = 'r';
        p[0x1A] = 6;
    }
}

void WebNet_SetVsQuestionCount(int count) {
    if (count < 1) count = 30;
    if (count > 100) count = 100;
    g_VsQuestionCount = count;
    g_net.questionCount = count;
}

void WebNet_EnterVsMatch(int myAid, int activeMask, uint32_t matchSeed, int questionCount, int isLeftHanded) {
    int aid;
    uint16_t mask;

    if (myAid < 0 || myAid >= WEB_NET_MAX_PLAYERS) myAid = 0;
    mask = (uint16_t)(activeMask & 0xFFFF);
    mask |= (uint16_t)(1u << myAid);
    if (questionCount < 1) questionCount = 30;
    if (questionCount > 100) questionCount = 100;

    g_net.onlineActive  = 1;
    g_net.myAid         = (uint16_t)myAid;
    g_net.activeMask    = mask;
    g_net.matchSeed     = matchSeed;
    g_net.questionCount = questionCount;
    g_VsQuestionCount   = questionCount;
    g_net.dnfGraceSec   = -1;
    g_net.localSendSeq  = 0;
    memset(g_net.localSendBuf, 0, sizeof(g_net.localSendBuf));
    memset(g_net.peerRecvBuf, 0, sizeof(g_net.peerRecvBuf));

    /* Pre-populate cmd=2 ready packets (AID 0 carries matchSeed) and reset per-match roster stats */
    for (aid = 0; aid < WEB_NET_MAX_PLAYERS; aid++) {
        uint8_t inMatch = (mask & (1u << aid)) ? 1u : 0u;
        g_net.roster[aid].present = inMatch;
        g_net.roster[aid].ready = inMatch;
        g_net.roster[aid].solved = 0;
        g_net.roster[aid].finishFrames = 0;
        g_net.roster[aid].status = WEB_NET_STATUS_RACING;
        if (inMatch) {
            uint32_t hdr = 2u | ((uint32_t)mask << 8);
            uint32_t pay = (aid == 0) ? matchSeed : 0u;
            wr32_le(&g_net.peerRecvBuf[aid][0], hdr);
            wr32_le(&g_net.peerRecvBuf[aid][4], pay);
        }
    }
    g_net.rosterVersion++;

    /* Sync native wireless context & globals cleanly */
    g_WhCommDisconnectFlag = 0;
    if (g_WhCommCtx) {
        WebNet_SyncWhCommCtx(g_WhCommCtx);
    }

    if (!g_vsPrevLeftHandedValid) {
        g_vsPrevLeftHanded = g_IsLeftHanded;
        g_vsPrevLeftHandedValid = 1;
    }
    g_AppMode         = APP_MODE_WIRELESS;
    g_PlayMode        = PLAY_MODE_VS_CALC;
    g_IsLeftHanded    = isLeftHanded ? 1u : 0u;
    g_LastGameSceneId = SCENE_CALC_100;

    /* Seed RNG deterministically and jump straight into synchronized 3-2-1 Countdown */
    Rng_Init(matchSeed);
    g_FadeMode     = 0;
    g_FadeNextMode = 3;
    g_FadeTimer    = 0;
    SceneMgr_ChangeScene(SCENE_COUNTDOWN);
    g_NextSceneId  = SCENE_COUNTDOWN;
}

void WebNet_LeaveMatch(void) {
    g_net.onlineActive = 0;
    g_net.dnfGraceSec  = -1;
    g_WhCommDisconnectFlag = 0;
    if (g_WhCommCtx) {
        g_WhCommCtx->mode = 0;
        g_WhCommCtx->aid = -1;
        g_WhCommCtx->abortFlag = 0;
        g_WhCommCtx->recvMask = 0;
        g_WhCommCtx->usingWhBitmap = 0;
    }
    if (g_vsPrevLeftHandedValid) {
        g_IsLeftHanded = g_vsPrevLeftHanded;
        g_vsPrevLeftHandedValid = 0;
    }
    g_AppMode      = APP_MODE_WIRELESS;
    g_PlayMode     = PLAY_MODE_NONE;
    g_FadeMode     = 0;
    g_FadeNextMode = 3;
    g_FadeTimer    = 0;
    SceneMgr_ChangeScene(SCENE_WIRELESS_MENU);
    g_NextSceneId  = SCENE_WIRELESS_MENU;
}

void WebNet_SetPeerPacket(int aid, int cmd, int flags, uint32_t payload) {
    uint32_t hdr;
    if (aid < 0 || aid >= WEB_NET_MAX_PLAYERS) return;
    if (flags == 0) flags = (int)g_net.activeMask;
    hdr = ((uint32_t)cmd & 0xFFu) | (((uint32_t)flags & 0xFFFFFFu) << 8);
    wr32_le(&g_net.peerRecvBuf[aid][0], hdr);
    wr32_le(&g_net.peerRecvBuf[aid][4], payload);

    if (aid == 0 && (cmd & 0xFF) == 2) {
        g_net.matchSeed = payload;
    }

    /* Keep roster progress/finish mirrored even if caller only pushes peer packets */
    if (g_net.roster[aid].present) {
        if ((cmd & 0xFF) == 3) {
            uint8_t s = (payload > 100u) ? 100u : (uint8_t)payload;
            if (g_net.roster[aid].status == WEB_NET_STATUS_RACING && g_net.roster[aid].solved != s) {
                g_net.roster[aid].solved = s;
                g_net.rosterVersion++;
            }
        } else if ((cmd & 0xFF) == 4) {
            uint16_t ff = (payload > 0xFFFFu) ? 0xFFFFu : (uint16_t)payload;
            uint8_t newStatus = WEB_NET_STATUS_FINISHED;
            if (ff == WEB_NET_SCORE_DNF) {
                newStatus = WEB_NET_STATUS_DNF;
            } else if (ff == WEB_NET_SCORE_LEFT) {
                newStatus = WEB_NET_STATUS_LEFT;
            }
            if (g_net.roster[aid].status != newStatus || g_net.roster[aid].finishFrames != ff) {
                g_net.roster[aid].status = newStatus;
                g_net.roster[aid].finishFrames = ff;
                if (newStatus == WEB_NET_STATUS_FINISHED) {
                    g_net.roster[aid].solved = (uint8_t)g_net.questionCount;
                }
                g_net.rosterVersion++;
            }
        }
    }
}

uint32_t WebNet_GetLocalPacketSeq(void) {
    return g_net.localSendSeq;
}

int WebNet_GetLocalPacketCmd(void) {
    return (int)(g_net.localSendBuf[0] & 0xFFu);
}

uint32_t WebNet_GetLocalPacketPayload(void) {
    return rd32_le(&g_net.localSendBuf[4]);
}

void WebNet_SetLinkLevel(int level) {
    if (level < 0) level = 0;
    if (level > 3) level = 3;
    g_net.linkLevel = (uint8_t)level;
}

int WebNet_GetLinkLevel(void) {
    return (int)g_net.linkLevel;
}

uint16_t WebNet_GetMyAid(void) {
    return g_net.myAid;
}

uint16_t WebNet_GetActiveMask(void) {
    return g_net.activeMask;
}

uint32_t WebNet_GetMatchSeed(void) {
    return g_net.matchSeed;
}

void WebNet_SetRosterEntry(int aid, const char *nameUtf8, int favColor,
                           int present, int ready, int solved,
                           int finishFrames, int status) {
    WebNetPlayer *pl;
    if (aid < 0 || aid >= WEB_NET_MAX_PLAYERS) return;
    pl = &g_net.roster[aid];
    copy_name_utf8(pl->name, nameUtf8, aid);
    pl->favColor     = (uint8_t)(favColor & 0x0F);
    pl->present      = present ? 1u : 0u;
    pl->ready        = ready ? 1u : 0u;
    pl->solved       = (solved < 0) ? 0u : (solved > 100 ? 100u : (uint8_t)solved);
    pl->finishFrames = (finishFrames < 0) ? 0u : (finishFrames > 0xFFFF ? 0xFFFFu : (uint16_t)finishFrames);
    pl->status       = (uint8_t)(status & 3);
    g_net.rosterVersion++;
}

void WebNet_ClearRoster(void) {
    int i;
    for (i = 0; i < WEB_NET_MAX_PLAYERS; i++) {
        g_net.roster[i].present = 0;
        g_net.roster[i].ready = 0;
        g_net.roster[i].solved = 0;
        g_net.roster[i].finishFrames = 0;
        g_net.roster[i].status = WEB_NET_STATUS_RACING;
    }
    g_net.rosterVersion++;
}

const WebNetPlayer *WebNet_GetRosterSlot(int aid) {
    if (aid < 0 || aid >= WEB_NET_MAX_PLAYERS) return 0;
    return &g_net.roster[aid];
}

void WebNet_SetDnfGrace(int secondsRemaining) {
    if (g_net.dnfGraceSec != secondsRemaining) {
        g_net.dnfGraceSec = secondsRemaining;
        g_net.rosterVersion++;
    }
}

void WebNet_SetQueueCounts(int onlineOk, int wait30, int wait50, int wait100) {
    int normOnline = (onlineOk > 0) ? 1 : ((onlineOk == 0) ? 0 : -1);
    int w0 = (wait30  < 0) ? 0 : ((wait30  > 99) ? 99 : wait30);
    int w1 = (wait50  < 0) ? 0 : ((wait50  > 99) ? 99 : wait50);
    int w2 = (wait100 < 0) ? 0 : ((wait100 > 99) ? 99 : wait100);
    if (g_net.queueOnline != normOnline ||
        g_net.queueWaiting[0] != w0 ||
        g_net.queueWaiting[1] != w1 ||
        g_net.queueWaiting[2] != w2) {
        g_net.queueOnline = normOnline;
        g_net.queueWaiting[0] = w0;
        g_net.queueWaiting[1] = w1;
        g_net.queueWaiting[2] = w2;
        g_net.queueVersion++;
    }
}

void WebNet_GetQueueCounts(int *outOnline, int outWait[3], uint32_t *outVersion) {
    if (outOnline) *outOnline = g_net.queueOnline;
    if (outWait) {
        outWait[0] = g_net.queueWaiting[0];
        outWait[1] = g_net.queueWaiting[1];
        outWait[2] = g_net.queueWaiting[2];
    }
    if (outVersion) *outVersion = g_net.queueVersion;
}

/* ---- WhComm Hooks ---- */

void WebNet_SyncWhCommCtx(void *ctx_ptr) {
    WhCommCtx *ctx = (WhCommCtx *)ctx_ptr;
    if (!ctx || !g_net.onlineActive) return;
    ctx->isParent      = (g_net.myAid == 0) ? 1 : 0;
    ctx->aid           = (int)g_net.myAid;
    ctx->mode          = 1;
    ctx->pktSize       = 8;
    ctx->usingWhBitmap = (int)g_net.activeMask;
    ctx->recvMask      = (uint32_t)g_net.activeMask;
    ctx->abortFlag     = 0;
    ctx->sendBusy      = 0;
    g_WhCommDisconnectFlag = 0;
}

void WebNet_OnLocalSendPacket(uint8_t cmd, const void *payload, uint32_t payloadLen) {
    uint32_t p32 = 0;
    uint32_t hdr;
    uint8_t prevCmd = g_net.localSendBuf[0];
    uint32_t prevPay = rd32_le(&g_net.localSendBuf[4]);

    if (payload && payloadLen >= 4) {
        memcpy(&p32, payload, 4);
    }
    /* In SCENE_WIRELESS_VS_LOBBY (cmd=2), keep server matchSeed if we are AID 0 */
    if (cmd == 2 && g_net.myAid == 0) {
        p32 = g_net.matchSeed;
    }

    hdr = (uint32_t)cmd | ((uint32_t)g_net.activeMask << 8);
    wr32_le(&g_net.localSendBuf[0], hdr);
    wr32_le(&g_net.localSendBuf[4], p32);

    /* Mirror into our own slot in peerRecvBuf */
    wr32_le(&g_net.peerRecvBuf[g_net.myAid][0], hdr);
    wr32_le(&g_net.peerRecvBuf[g_net.myAid][4], p32);

    if (cmd != prevCmd || p32 != prevPay || g_net.localSendSeq == 0) {
        g_net.localSendSeq++;
    }

    /* Update our own roster entry live */
    if (cmd == 3) {
        uint8_t s = (p32 > 100u) ? 100u : (uint8_t)p32;
        if (g_net.roster[g_net.myAid].solved != s) {
            g_net.roster[g_net.myAid].solved = s;
            g_net.rosterVersion++;
        }
    } else if (cmd == 4) {
        uint16_t ff = (p32 > 0xFFFFu) ? 0xFFFFu : (uint16_t)p32;
        if (g_net.roster[g_net.myAid].status != WEB_NET_STATUS_FINISHED ||
            g_net.roster[g_net.myAid].finishFrames != ff) {
            g_net.roster[g_net.myAid].status = (ff == WEB_NET_SCORE_DNF) ? WEB_NET_STATUS_DNF :
                                               (ff == WEB_NET_SCORE_LEFT) ? WEB_NET_STATUS_LEFT :
                                               WEB_NET_STATUS_FINISHED;
            g_net.roster[g_net.myAid].finishFrames = ff;
            if (g_net.roster[g_net.myAid].status == WEB_NET_STATUS_FINISHED) {
                g_net.roster[g_net.myAid].solved = (uint8_t)g_net.questionCount;
            }
            g_net.rosterVersion++;
        }
    }
}

int WebNet_ReadPeerPacket(int aid, uint32_t *out_hdr_raw, void *out_payload, uint32_t payloadLen) {
    if (aid < 0 || aid >= WEB_NET_MAX_PLAYERS) return 0;
    if ((g_net.activeMask & (1u << aid)) == 0) return 0;
    if (out_hdr_raw) {
        *out_hdr_raw = rd32_le(&g_net.peerRecvBuf[aid][0]);
    }
    if (out_payload && payloadLen > 0) {
        uint32_t n = (payloadLen > 4u) ? 4u : payloadLen;
        memcpy(out_payload, &g_net.peerRecvBuf[aid][4], n);
    }
    return 1;
}

/* ---- Native 16-Player Post-Match Scoreboard (SCENE_RESULT Main / Left Screen) ---- */

typedef struct ScoreboardState {
    int      active;
    void    *textMgr;
    int      page;           /* 0 = ranks 1..8, 1 = ranks 9..16 */
    int      totalPages;     /* 1 or 2 */
    int      autoSelected;   /* set once after match finishes to jump to local player's page */
    uint32_t lastDrawnVer;
    int      lastDrawnPage;
    int      lastAllDone;
    uint8_t  lastLeftHanded;
} ScoreboardState;

static ScoreboardState g_sb;

/* Convert 8-bit RGB to NDS RGB555 */
static inline uint16_t make_rgb555(int r, int g, int b) {
    return (uint16_t)(((r >> 3) & 31) | (((g >> 3) & 31) << 5) | (((b >> 3) & 31) << 10));
}

/* Main BG1 pixel-exact portrait helper (charBase=3 -> +0xC000, 32x24 4bpp tiles = 24 KiB)
 * Portrait coords: px in [0..191] (left->right), py in [0..255] (top->bottom).
 * Book-mode inverse mapping: dx = 255 - py, dy = px.
 */
static void sb_bg1_set_px(int px, int py, uint8_t c) {
    uint8_t *bg1_char = &g_nds_vram[NDS_VRAM_MAIN_BG_OFF + 0xC000u];
    int dx, dy, tx, ty, lx, ly, tile;
    uint8_t *b;
    if (px < 0 || px >= 192 || py < 0 || py >= 256) return;
    if (g_IsLeftHanded != 0) {
        dx = py;
        dy = 191 - px;
    } else {
        dx = 255 - py;
        dy = px;
    }
    tx = dx >> 3;
    ty = dy >> 3;
    lx = dx & 7;
    ly = dy & 7;
    tile = ty * 32 + tx;
    b = &bg1_char[tile * 32 + ly * 4 + (lx >> 1)];
    if (lx & 1) {
        *b = (uint8_t)((*b & 0x0Fu) | ((c & 0x0Fu) << 4));
    } else {
        *b = (uint8_t)((*b & 0xF0u) | (c & 0x0Fu));
    }
}

static void sb_bg1_fill_rect(int px, int py, int pw, int ph, uint8_t c) {
    int x, y;
    for (y = py; y < py + ph; y++) {
        for (x = px; x < px + pw; x++) {
            sb_bg1_set_px(x, y, c);
        }
    }
}

typedef struct RankedSlot {
    int      aid;
    int      rank;       /* competition rank 1..16 (0 if not finished) */
    int      sortGroup;  /* 0=finished, 1=racing, 2=dnf, 3=left */
    uint16_t frames;
    uint8_t  solved;
} RankedSlot;

static int compare_ranked_slots(const RankedSlot *a, const RankedSlot *b) {
    if (a->sortGroup != b->sortGroup) {
        return a->sortGroup - b->sortGroup;
    }
    if (a->sortGroup == 0) {
        /* Finished: ascending by finishFrames */
        if (a->frames != b->frames) {
            return (int)a->frames - (int)b->frames;
        }
        return a->aid - b->aid;
    }
    if (a->sortGroup == 1 || a->sortGroup == 2) {
        /* Racing or DNF: descending by solved count */
        if (a->solved != b->solved) {
            return (int)b->solved - (int)a->solved;
        }
        return a->aid - b->aid;
    }
    return a->aid - b->aid;
}

static int build_sorted_roster(RankedSlot out[WEB_NET_MAX_PLAYERS], int *outLocalIdx) {
    int count = 0;
    int aid, i, j;
    *outLocalIdx = 0;

    for (aid = 0; aid < WEB_NET_MAX_PLAYERS; aid++) {
        const WebNetPlayer *pl = &g_net.roster[aid];
        RankedSlot *rs;
        if (!pl->present && (g_net.activeMask & (1u << aid)) == 0) {
            continue;
        }
        rs = &out[count++];
        rs->aid    = aid;
        rs->rank   = 0;
        rs->frames = pl->finishFrames;
        rs->solved = pl->solved;
        if (pl->status == WEB_NET_STATUS_FINISHED && pl->finishFrames < WEB_NET_SCORE_DNF) {
            rs->sortGroup = 0;
        } else if (pl->status == WEB_NET_STATUS_RACING) {
            rs->sortGroup = 1;
        } else if (pl->status == WEB_NET_STATUS_DNF || pl->finishFrames == WEB_NET_SCORE_DNF) {
            rs->sortGroup = 2;
        } else {
            rs->sortGroup = 3;
        }
    }

    /* Insertion sort (N <= 16) */
    for (i = 1; i < count; i++) {
        RankedSlot key = out[i];
        j = i - 1;
        while (j >= 0 && compare_ranked_slots(&out[j], &key) > 0) {
            out[j + 1] = out[j];
            j--;
        }
        out[j + 1] = key;
    }

    /* Assign competition ranks for finished players (1, 1, 3 on ties) */
    for (i = 0; i < count; i++) {
        if (out[i].sortGroup == 0) {
            if (i > 0 && out[i - 1].sortGroup == 0 && out[i].frames == out[i - 1].frames) {
                out[i].rank = out[i - 1].rank;
            } else {
                out[i].rank = i + 1;
            }
        } else {
            out[i].rank = 0;
        }
        if (out[i].aid == (int)g_net.myAid) {
            *outLocalIdx = i;
        }
    }
    return count;
}

static void sb_write_4bpp(uint8_t *chr, int px, int py, uint8_t c) {
    int dx, dy, tx, ty, lx, ly, tile;
    uint8_t *b;
    if (px < 0 || px >= 192 || py < 0 || py >= 256) return;
    if (g_IsLeftHanded != 0) {
        dx = py;
        dy = 191 - px;
    } else {
        dx = 255 - py;
        dy = px;
    }
    tx = dx >> 3;
    ty = dy >> 3;
    lx = dx & 7;
    ly = dy & 7;
    tile = ty * 32 + tx;
    b = &chr[tile * 32 + ly * 4 + (lx >> 1)];
    if (lx & 1) {
        *b = (uint8_t)((*b & 0x0Fu) | ((c & 0x0Fu) << 4));
    } else {
        *b = (uint8_t)((*b & 0xF0u) | (c & 0x0Fu));
    }
}

static void sb_sub_set_px(int px, int py, uint8_t c) {
    sb_write_4bpp(&g_nds_vram[NDS_VRAM_SUB_BG_OFF + 0x0C000u], px, py, c);
}

static void sb_sub_fill_rect(int px, int py, int pw, int ph, uint8_t c) {
    int x, y;
    for (y = py; y < py + ph; y++) {
        for (x = px; x < px + pw; x++) {
            sb_sub_set_px(x, y, c);
        }
    }
}

static void sb_sub_draw_header_btn(int x, int y, int w, int h, uint8_t fill, uint8_t border, uint8_t innerRim) {
    /* Authentic sharp-rect DS header button with straight-down (dx=0, dy=+2px) neutral grey shadow */
    sb_sub_fill_rect(x, y + h, w, 2, 10);
    sb_sub_fill_rect(x, y, w, h, border);
    if (innerRim) {
        sb_sub_fill_rect(x + 1, y + 1, w - 2, h - 2, innerRim);
        sb_sub_fill_rect(x + 2, y + 2, w - 4, h - 4, fill);
    } else {
        sb_sub_fill_rect(x + 1, y + 1, w - 2, h - 2, fill);
    }
}

static void sb_sub_draw_btn(int x, int y, int w, int h, uint8_t fill, uint8_t border, uint8_t innerRim) {
    /* Authentic Brain Age straight-down soft grey drop shadow (dx=0, dy=+2px) */
    sb_sub_fill_rect(x + 2, y + h,     w - 4, 2, 10);
    sb_sub_fill_rect(x + 1, y + h - 1, w - 2, 2, 10);
    sb_sub_fill_rect(x + 2, y, w - 4, h, border);
    sb_sub_fill_rect(x + 1, y + 1, w - 2, h - 2, border);
    sb_sub_fill_rect(x, y + 2, w, h - 4, border);
    if (innerRim) {
        sb_sub_fill_rect(x + 2, y + 2, w - 4, h - 4, innerRim);
        sb_sub_fill_rect(x + 3, y + 3, w - 6, h - 6, fill);
    } else {
        sb_sub_fill_rect(x + 2, y + 2, w - 4, h - 4, fill);
    }
}

static void sb_text_set_px(void *ctx, int px, int py, uint8_t c) {
    int is_main = (ctx != 0) ? 1 : 0;
    uint8_t *chr = is_main
        ? (uint8_t *)G2_GetBG0CharPtr()
        : &g_nds_vram[NDS_VRAM_SUB_BG_OFF + 0x14000u];
    sb_write_4bpp(chr, px, py, c);
}

static void sb_init_text_pal(uint16_t *pal15) {
    pal15[0]  = 0x0000;
    /* 1..3: Charcoal (regular rows) */
    pal15[1]  = make_rgb555(160, 170, 164);
    pal15[2]  = make_rgb555(88, 96, 92);
    pal15[3]  = make_rgb555(28, 34, 30);
    /* 4..6: Dark emerald green (local player highlight & bottom page button) */
    pal15[4]  = make_rgb555(120, 198, 152);
    pal15[5]  = make_rgb555(40, 146, 84);
    pal15[6]  = make_rgb555(12, 108, 52);
    /* 7..9: Crisp white (crimson Leave button) */
    pal15[7]  = make_rgb555(212, 236, 224);
    pal15[8]  = make_rgb555(240, 250, 245);
    pal15[9]  = make_rgb555(255, 255, 255);
    /* 10..12: Muted slate grey */
    pal15[10] = make_rgb555(184, 194, 188);
    pal15[11] = make_rgb555(132, 144, 138);
    pal15[12] = make_rgb555(86, 102, 94);
    /* 13..15: Vibrant red (#1 rank & DNF grace countdown) */
    pal15[13] = make_rgb555(240, 164, 172);
    pal15[14] = make_rgb555(232, 84, 96);
    pal15[15] = make_rgb555(220, 22, 38);
}

static void sb_redraw(int allFinished) {
    static const uint8_t R_DARK[4]  = { 1, 1, 2, 3 };
    static const uint8_t R_GREEN[4] = { 4, 4, 5, 6 };
    static const uint8_t R_WHITE[4] = { 7, 7, 8, 9 };
    static const uint8_t R_RED[4]   = { 13, 13, 14, 15 };
    RankedSlot sorted[WEB_NET_MAX_PLAYERS];
    int localIdx = 0;
    int total, startIdx, endIdx, r;
    char buf[48];
    uint8_t *bg1_char      = &g_nds_vram[NDS_VRAM_MAIN_BG_OFF + 0xC000u];
    uint8_t *bg0_char      = (uint8_t *)G2_GetBG0CharPtr();
    uint8_t *sub_bg3_char  = &g_nds_vram[NDS_VRAM_SUB_BG_OFF + 0x0C000u];
    uint8_t *sub_bg2_char  = &g_nds_vram[NDS_VRAM_SUB_BG_OFF + 0x14000u];

    if (!g_sb.active || !g_sb.textMgr) return;

    total = build_sorted_roster(sorted, &localIdx);
    g_sb.totalPages = (total > 8) ? 2 : 1;
    if (allFinished && !g_sb.autoSelected) {
        g_sb.page = (localIdx >= 8 && g_sb.totalPages > 1) ? 1 : 0;
        g_sb.autoSelected = 1;
    }
    if (g_sb.page >= g_sb.totalPages) {
        g_sb.page = 0;
    }

    /* Clear Main BG1/BG0 & Sub BG3/BG2 cleanly */
    memset(bg1_char, 0, 32 * 24 * 32);
    memset(bg0_char, 0, 32 * 24 * 32);
    memset(sub_bg3_char, 0, 32 * 24 * 32);
    memset(sub_bg2_char, 0, 32 * 24 * 32);

    /* Ensure Main & Sub Pal 14/15 + Sub BG priorities remain intact after ResultScene loads */
    {
        uint16_t *pal14     = (uint16_t *)&g_nds_pal[14 * 32];
        uint16_t *pal15     = (uint16_t *)&g_nds_pal[15 * 32];
        uint16_t *sub_pal14 = (uint16_t *)&g_nds_pal[0x400 + 14 * 32];
        uint16_t *sub_pal15 = (uint16_t *)&g_nds_pal[0x400 + 15 * 32];
        memcpy(sub_pal14, pal14, 32);
        sb_init_text_pal(pal15);
        sb_init_text_pal(sub_pal15);
        /* Keep Sub BG0 (white result card) ABOVE Sub BG1 (header belt) so no green band bleeds! */
        NDS_REG16(0x04001008u) = (uint16_t)((NDS_REG16(0x04001008u) & ~3u) | 2u); /* Sub BG0 prio 2 */
        NDS_REG16(0x0400100Au) = (uint16_t)((NDS_REG16(0x0400100Au) & ~3u) | 3u); /* Sub BG1 prio 3 */
        NDS_REG16(0x0400100Cu) = (uint16_t)((5u << 2) | (5u << 8) | 0u);          /* Sub BG2: Text prio 0 */
        NDS_REG16(0x0400100Eu) = (uint16_t)((3u << 2) | (4u << 8) | 1u);          /* Sub BG3: Buttons prio 1 */
        /* Zero scroll offsets on our custom 1:1 32x24 BG layers (Left-Handed native sets VOFS=64) */
        NDS_REG32(0x04000010u) = 0u; /* Main BG0 HOFS/VOFS = 0 */
        NDS_REG32(0x04000014u) = 0u; /* Main BG1 HOFS/VOFS = 0 */
        NDS_REG32(0x04001018u) = 0u; /* Sub BG2 HOFS/VOFS = 0 */
        NDS_REG32(0x0400101Cu) = 0u; /* Sub BG3 HOFS/VOFS = 0 */
    }

    /* Sub-header strip with clean 2px white gap below mint header belt (py = 33..52) */
    sb_bg1_fill_rect(4, 33, 184, 19, 5);
    sb_bg1_fill_rect(4, 52, 184, 1, 3);
    if (g_sb.totalPages > 1) {
        snprintf(buf, sizeof(buf), "%s (%d/%d)", allFinished ? "RESULTS" : "STANDINGS", g_sb.page + 1, g_sb.totalPages);
    } else {
        snprintf(buf, sizeof(buf), "%s (%dP)", allFinished ? "RESULTS" : "STANDINGS", total);
    }
    WebUi_DrawTextTruncated(g_sb.textMgr, sb_text_set_px, (void *)1,
                            8, 32, 19, 176, buf, R_GREEN);

    /* Render up to 8 rows on active page (py = 54..221, 20px row + 1px divider = 21px) */
    startIdx = g_sb.page * 8;
    endIdx = startIdx + 8;
    if (endIdx > total) endIdx = total;

    for (r = 0; r < 8; r++) {
        int py_row = 54 + r * 21;
        int idx = startIdx + r;
        int isMe;
        const WebNetPlayer *pl;
        char rankBuf[8];
        char timeBuf[16];
        int timeW, timePx;
        const uint8_t *rankCol;
        const uint8_t *rowCol;

        if (idx >= endIdx) {
            sb_bg1_fill_rect(4, py_row, 184, 20, 7);
            sb_bg1_fill_rect(4, py_row + 20, 184, 1, 4);
            continue;
        }

        pl = &g_net.roster[sorted[idx].aid];
        isMe = (sorted[idx].aid == (int)g_net.myAid);

        if (isMe) {
            sb_bg1_fill_rect(4, py_row, 184, 20, 2);
            sb_bg1_fill_rect(4, py_row, 3, 20, 3);
            sb_bg1_fill_rect(4, py_row, 184, 1, 3);
            sb_bg1_fill_rect(4, py_row + 19, 184, 1, 3);
        } else {
            sb_bg1_fill_rect(4, py_row, 184, 20, (r & 1) ? 1 : 7);
            sb_bg1_fill_rect(4, py_row + 20, 184, 1, 4);
        }

        /* Red strictly reserved for #1 ranks; local player row uses dark emerald green */
        rowCol  = isMe ? R_GREEN : R_DARK;
        rankCol = (sorted[idx].rank == 1) ? R_RED : rowCol;

        if (sorted[idx].rank > 0) {
            snprintf(rankBuf, sizeof(rankBuf), "%d.", sorted[idx].rank);
        } else {
            snprintf(rankBuf, sizeof(rankBuf), "-");
        }
        WebUi_DrawTextTruncated(g_sb.textMgr, sb_text_set_px, (void *)1,
                                9, py_row, 20, 24, rankBuf, rankCol);

        /* Right status / time column right-aligned cleanly inside px = 184 */
        if (sorted[idx].sortGroup == 0) {
            int f = (int)sorted[idx].frames;
            int mins = f / 3600;
            int secs = (f / 60) % 60;
            int cs   = ((f % 60) * 100) / 60;
            if (f >= 35999) {
                mins = 9; secs = 59; cs = 99;
            }
            snprintf(timeBuf, sizeof(timeBuf), "%d:%02d.%02d", mins, secs, cs);
        } else if (sorted[idx].sortGroup == 1) {
            snprintf(timeBuf, sizeof(timeBuf), "%d/%d", (int)sorted[idx].solved, (int)g_net.questionCount);
        } else if (sorted[idx].sortGroup == 2) {
            snprintf(timeBuf, sizeof(timeBuf), "DNF %d/%d", (int)sorted[idx].solved, (int)g_net.questionCount);
        } else {
            snprintf(timeBuf, sizeof(timeBuf), "LEFT");
        }
        timeW = WebUi_MeasureTextWidth(g_sb.textMgr, timeBuf);
        /* Right-align every status/time string strictly to rightEdge = 186 (>= 6px clear of spine) */
        timePx = 186 - timeW;
        if (timePx < 72) timePx = 72;

        /* Dynamic name column width with guaranteed 6px gap before status/time column */
        {
            int nameMaxW = timePx - 34 - 6;
            if (nameMaxW < 18) nameMaxW = 18;
            WebUi_DrawTextTruncated(g_sb.textMgr, sb_text_set_px, (void *)1,
                                    34, py_row, 20, nameMaxW, pl->name, rowCol);
        }
        WebUi_DrawTextTruncated(g_sb.textMgr, sb_text_set_px, (void *)1,
                                timePx, py_row, 20, timeW + 2, timeBuf, rowCol);
    }

    /* Main footer pill (py = 224..250) */
    sb_bg1_fill_rect(4, 224, 184, 26, 5);
    sb_bg1_fill_rect(4, 224, 184, 1, 3);
    if (g_net.dnfGraceSec >= 0 && !allFinished) {
        snprintf(buf, sizeof(buf), "Finish in %ds...", g_net.dnfGraceSec);
        WebUi_DrawTextCentered(g_sb.textMgr, sb_text_set_px, (void *)1,
                               4, 224, 184, 26, buf, R_RED);
    } else if (g_sb.totalPages > 1) {
        snprintf(buf, sizeof(buf), "Page %d of %d", g_sb.page + 1, g_sb.totalPages);
        WebUi_DrawTextCentered(g_sb.textMgr, sb_text_set_px, (void *)1,
                               4, 224, 184, 26, buf, R_DARK);
    } else {
        WebUi_DrawTextCentered(g_sb.textMgr, sb_text_set_px, (void *)1,
                               4, 224, 184, 26, "Tap Next to play again", R_DARK);
    }

    /* ---- Sub (right) screen controls ----
     * Full-width seamless mint header bar (py = 0..31) covering Sub BG0's dark green strip,
     * with crimson Leave on the left and native Next OBJ sprite cleanly on top-right! */
    sb_sub_fill_rect(0, 0, 192, 32, 11);
    sb_sub_draw_header_btn(4, 4, 60, 23, 8, 9, 7);
    WebUi_DrawTextCentered(g_sb.textMgr, sb_text_set_px, (void *)0,
                           4, 4, 60, 23, "Leave", R_WHITE);

    /* Bottom of Sub screen (clean 2px white separation beneath black "#X out of N" ranking frame):
     * Touch-friendly < Page 1/2 > button with optically centered pixel chevrons & even 1 / 2 kerning! */
    if (g_sb.totalPages > 1) {
        char pStr[4], tStr[4];
        int wPage, wP, wSlash, wT, groupW, gx, cy, capH, pyTop;
        const int bx = 30, by = 233, bw = 132, bh = 21;
        const int chevW = 5, chevGap = 8, slashPad = 2;

        sb_sub_draw_btn(bx, by, bw, bh, 2, 6, 7);

        snprintf(pStr, sizeof(pStr), "%d", g_sb.page + 1);
        snprintf(tStr, sizeof(tStr), "%d", g_sb.totalPages);
        wPage  = WebUi_MeasureTextWidth(g_sb.textMgr, "Page ");
        wP     = WebUi_MeasureTextWidth(g_sb.textMgr, pStr);
        wSlash = WebUi_MeasureTextWidth(g_sb.textMgr, "/");
        wT     = WebUi_MeasureTextWidth(g_sb.textMgr, tStr);

        groupW = chevW + chevGap + wPage + wP + slashPad + wSlash + slashPad + wT + chevGap + chevW;
        gx = bx + (bw - groupW) / 2;
        capH = WebUi_GetCapHeight(g_sb.textMgr);
        pyTop = by + (bh - capH) / 2;
        cy = pyTop + capH / 2; /* exact vertical ink midpoint of "Page" */

        /* Crisp 5x7 left chevron '<' centered exactly at cy */
        sb_sub_fill_rect(gx + 0, cy,     2, 1, 6);
        sb_sub_fill_rect(gx + 1, cy - 1, 2, 1, 6);
        sb_sub_fill_rect(gx + 1, cy + 1, 2, 1, 6);
        sb_sub_fill_rect(gx + 2, cy - 2, 2, 1, 6);
        sb_sub_fill_rect(gx + 2, cy + 2, 2, 1, 6);
        sb_sub_fill_rect(gx + 3, cy - 3, 2, 1, 6);
        sb_sub_fill_rect(gx + 3, cy + 3, 2, 1, 6);
        gx += chevW + chevGap;

        /* "Page " + page digit + 2px + "/" + 2px + total digit (zero crowding on "1/") */
        WebUi_DrawText(g_sb.textMgr, sb_text_set_px, (void *)0, gx, pyTop, "Page ", R_GREEN);
        gx += wPage;
        WebUi_DrawText(g_sb.textMgr, sb_text_set_px, (void *)0, gx, pyTop, pStr, R_GREEN);
        gx += wP + slashPad;
        WebUi_DrawText(g_sb.textMgr, sb_text_set_px, (void *)0, gx, pyTop, "/", R_GREEN);
        gx += wSlash + slashPad;
        WebUi_DrawText(g_sb.textMgr, sb_text_set_px, (void *)0, gx, pyTop, tStr, R_GREEN);
        gx += wT + chevGap;

        /* Crisp 5x7 right chevron '>' centered exactly at cy */
        sb_sub_fill_rect(gx + 3, cy,     2, 1, 6);
        sb_sub_fill_rect(gx + 2, cy - 1, 2, 1, 6);
        sb_sub_fill_rect(gx + 2, cy + 1, 2, 1, 6);
        sb_sub_fill_rect(gx + 1, cy - 2, 2, 1, 6);
        sb_sub_fill_rect(gx + 1, cy + 2, 2, 1, 6);
        sb_sub_fill_rect(gx + 0, cy - 3, 2, 1, 6);
        sb_sub_fill_rect(gx + 0, cy + 3, 2, 1, 6);
    }

    g_sb.lastDrawnVer   = g_net.rosterVersion;
    g_sb.lastDrawnPage  = g_sb.page;
    g_sb.lastAllDone    = allFinished;
    g_sb.lastLeftHanded = g_IsLeftHanded;
}

void WebNetScoreboard_Init(void) {
    uint16_t *bg1_scr     = (uint16_t *)&g_nds_vram[NDS_VRAM_MAIN_BG_OFF + 0x0800u];
    uint16_t *bg0_scr     = (uint16_t *)G2_GetBG0ScrPtr();
    uint16_t *sub_bg3_scr = (uint16_t *)&g_nds_vram[NDS_VRAM_SUB_BG_OFF  + 0x2000u];
    uint16_t *sub_bg2_scr = (uint16_t *)&g_nds_vram[NDS_VRAM_SUB_BG_OFF  + 0x2800u];
    uint16_t *pal14       = (uint16_t *)&g_nds_pal[14 * 32];
    uint16_t *pal15       = (uint16_t *)&g_nds_pal[15 * 32];
    uint16_t *sub_pal14   = (uint16_t *)&g_nds_pal[0x400 + 14 * 32];
    uint16_t *sub_pal15   = (uint16_t *)&g_nds_pal[0x400 + 15 * 32];
    int tx, ty;
    void *tm;

    WebNetScoreboard_Destroy();
    memset(&g_sb, 0, sizeof(g_sb));
    g_sb.lastDrawnPage = -1;
    g_sb.lastAllDone   = -1;

    /* Main BG2: authentic wireless green Calculation Battle header belt + dynamic x50/x100 count */
    MenuBg_LoadHeaderBelt((void *)Gfx_LoadMainBg2Scr, 0, (void *)GX_LoadBG2Char, 0,
                          3, 4, (void *)GX_LoadBGPltt, APP_MODE_WIRELESS, 0);
    if (g_net.questionCount == 50 || g_net.questionCount == 100) {
        MenuPatch_PatchCalcBattleHeaderCount((int)g_net.questionCount);
    }

    /* Dual-screen NFTR font owner via TextMgr */
    tm = AppHeap_AllocObj(0xf8);
    if (tm != 0) {
        void *v0   = G2_GetBG0CharPtr();
        void *v1   = G2_GetBG0ScrPtr();
        void *sChr = (void *)&g_nds_vram[NDS_VRAM_SUB_BG_OFF + 0x14000u];
        void *sScr = (void *)&g_nds_vram[NDS_VRAM_SUB_BG_OFF + 0x02800u];
        tm = TextMgr_Create(tm, (int32_t)(uintptr_t)v0, (int32_t)(uintptr_t)v1, 15,
                            (int32_t)(uintptr_t)sChr, (int32_t)(uintptr_t)sScr, 15,
                            2, 1, "/data/Text/general_eu_14.NFTR");
    }
    g_sb.textMgr = tm;

    /* Main BG1 & Sub BG3 procedural palette (Pal 14) */
    pal14[0]  = 0x0000;
    pal14[1]  = make_rgb555(244, 250, 246); /* soft alternating row */
    pal14[2]  = make_rgb555(202, 244, 220); /* local player mint highlight */
    pal14[3]  = make_rgb555(36, 162, 96);   /* wireless green accent */
    pal14[4]  = make_rgb555(214, 228, 220); /* subtle divider hairline */
    pal14[5]  = make_rgb555(232, 246, 238); /* sub-header / footer pill */
    pal14[6]  = make_rgb555(16, 118, 60);   /* deep forest green border */
    pal14[7]  = make_rgb555(255, 255, 255); /* pure white */
    pal14[8]  = make_rgb555(236, 20, 74);   /* Leave button crimson fill */
    pal14[9]  = make_rgb555(168, 12, 50);   /* Leave button crimson border */
    pal14[10] = make_rgb555(189, 189, 189); /* exact official straight-down button shadow grey */
    pal14[11] = make_rgb555(189, 255, 230); /* exact Sub header mint backing */
    memcpy(sub_pal14, pal14, 32);
    sb_init_text_pal(pal15);
    sb_init_text_pal(sub_pal15);

    for (ty = 0; ty < 24; ty++) {
        for (tx = 0; tx < 32; tx++) {
            uint16_t tile = (uint16_t)(ty * 32 + tx);
            bg1_scr[tile]     = (uint16_t)((14u << 12) | tile);
            bg0_scr[tile]     = (uint16_t)((15u << 12) | tile);
            sub_bg3_scr[tile] = (uint16_t)((14u << 12) | tile);
            sub_bg2_scr[tile] = (uint16_t)((15u << 12) | tile);
        }
    }
    memset(&bg1_scr[24 * 32],     0, 8 * 32 * sizeof(uint16_t));
    memset(&bg0_scr[24 * 32],     0, 8 * 32 * sizeof(uint16_t));
    memset(&sub_bg3_scr[24 * 32], 0, 8 * 32 * sizeof(uint16_t));
    memset(&sub_bg2_scr[24 * 32], 0, 8 * 32 * sizeof(uint16_t));
    NDS_REG32(0x04000010u) = 0u; /* Main BG0 HOFS/VOFS = 0 */
    NDS_REG32(0x04000014u) = 0u; /* Main BG1 HOFS/VOFS = 0 */
    NDS_REG32(0x04001018u) = 0u; /* Sub BG2 HOFS/VOFS = 0 */
    NDS_REG32(0x0400101Cu) = 0u; /* Sub BG3 HOFS/VOFS = 0 */

    g_sb.active = 1;
    g_sb.lastLeftHanded = g_IsLeftHanded;
    sb_redraw(0);
}

void WebNetScoreboard_Update(int touchFlipTriggered, uint16_t padTriggered, int allFinished) {
    if (!g_sb.active) return;

    NDS_REG32(0x04000010u) = 0u;
    NDS_REG32(0x04000014u) = 0u;
    NDS_REG32(0x04001018u) = 0u;
    NDS_REG32(0x0400101Cu) = 0u;

    if (g_sb.totalPages > 1) {
        /* Flip page on touch toggle, D-pad Left/Right/Up/Down, or L/R shoulders */
        int wantFlip = touchFlipTriggered || ((padTriggered & 0x03F0u) != 0);
        if (wantFlip) {
            g_sb.page ^= 1;
            Audio_PlaySfx(0x13);
        }
    }

    if (g_sb.lastDrawnVer != g_net.rosterVersion ||
        g_sb.lastDrawnPage != g_sb.page ||
        g_sb.lastAllDone != allFinished ||
        g_sb.lastLeftHanded != g_IsLeftHanded) {
        sb_redraw(allFinished);
    }
}

void WebNetScoreboard_Destroy(void) {
    if (g_sb.textMgr != 0) {
        TextMgr_Destroy(g_sb.textMgr);
        AppHeap_FreeObj(g_sb.textMgr);
        g_sb.textMgr = 0;
    }
    g_sb.active = 0;
}

int WebNetScoreboard_GetPage(void) {
    return g_sb.page;
}

int WebNetScoreboard_GetTotalPages(void) {
    return g_sb.totalPages;
}

/* ---- Diagnostic / Verification Helpers ---- */

int WebNet_GetCalcQuestionCount(void) {
    if (g_CurSceneId != SCENE_CALC_100 || !g_CalcScene) return -1;
    return ((const CalcWork *)g_CalcScene)->totalQuestions;
}

int WebNet_GetCalcProblemEncoded(int idx) {
    const CalcWork *w;
    if (g_CurSceneId != SCENE_CALC_100 || !g_CalcScene) return -1;
    w = (const CalcWork *)g_CalcScene;
    if (idx < 0 || idx >= w->totalQuestions) return -1;
    /* Pack (op << 16) | (lhs << 8) | rhs for deterministic comparison */
    return ((w->ops[idx] & 0xFF) << 16) | ((w->lhs[idx] & 0xFF) << 8) | (w->rhs[idx] & 0xFF);
}

int WebNet_GetVsResultRank(void) {
    if (g_CurSceneId != SCENE_RESULT || !g_ResultScene) return -1;
    return ((const ResultScene *)g_ResultScene)->vsRank;
}

int WebNet_GetVsResultPlayerCount(void) {
    if (g_CurSceneId != SCENE_RESULT || !g_ResultScene) return -1;
    return ((const ResultScene *)g_ResultScene)->vsPlayerCount;
}
