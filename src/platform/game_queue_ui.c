/* 100% Game-Native Nintendo DS "Queue Anywhere" Overlay & Right-Edge Tab.
 *
 * Pure portable C rendered directly onto the dual 192x256 DS portrait screens:
 *   - Cached /data/Text/general_eu_14.NFTR glyphs via web_ui.c
 *   - Authentic DS 15-bit RGB555 colors matching Brain Age's Wireless Green theme
 *   - Straight-down ONLY drop shadows (dx=0) matching real Brain Age UI
 *   - Crisp pixel-art single-person (9x11) and multi-person (14x11) icons
 *   - Smooth slide-to-right transition from Title orange header -> persistent
 *     right-edge bookmark tab ("Q" or waiting count) across all single-player scenes
 *   - Configurable preference ("Tab: Always" vs "Tab: Menu Only") both in-game and via transport
 *   - Native DS SDAT SFX (0x13 tap, 0x00 back, 0x27 Match Found chime) + SELECT/B controls
 */

#include "game_queue_ui.h"
#include "web_ui.h"
#include "web_net.h"
#include "web_lobby.h"
#include "nds_mmio.h"
#include "game/scene_ids.h"
#include <stdio.h>
#include <string.h>

/* ---- Game Engine Globals ---- */

extern int32_t  g_AppMode;
extern int32_t  g_PlayMode;
extern int32_t  g_CurSceneId;
extern uint8_t  g_IsLeftHanded;
extern int32_t  g_FadeMode;
extern int32_t  g_FadeDirection;
extern void    *Audio_PlaySfx(int32_t sfx);

/* ---- Anchor Modes & Layout Constants ---- */

enum {
    ANCHOR_HIDDEN       = 0,
    ANCHOR_TITLE_HEADER = 1, /* Title screen top orange "MENU" belt (x=92..188, y=3..27) */
    ANCHOR_RIGHT_TAB    = 2  /* Persistent right-edge bookmark tab (x=192-w..191, draggable y=3..227) */
};

#define Q_TITLE_X      92
#define Q_TITLE_Y      3
#define Q_TITLE_W      96
#define Q_PILL_H       25
#define Q_TAB_MIN_Y    3
#define Q_TAB_MAX_Y    227 /* 256 - Q_PILL_H - 4 (keeps 3px straight-down shadow unclipped) */
#define Q_SLIDE_MAX    28  /* Single smooth 28-frame (~0.47s) slide & morph animation */
#define Q_DRAG_THRESH  5   /* Vertical drag threshold in DS portrait pixels */

/* ---- DS RGB555 Palette & Text Ramps ---- */

static inline uint16_t q_rgb(int r, int g, int b) {
    return (uint16_t)(((r >> 3) & 31) | (((g >> 3) & 31) << 5) | (((b >> 3) & 31) << 10));
}

static inline uint32_t q_rgb555_to_rgba(uint16_t c) {
    uint32_t r5 = c & 0x1Fu;
    uint32_t g5 = (c >> 5) & 0x1Fu;
    uint32_t b5 = (c >> 10) & 0x1Fu;
    uint32_t r = (r5 << 3) | (r5 >> 2);
    uint32_t g = (g5 << 3) | (g5 >> 2);
    uint32_t b = (b5 << 3) | (b5 >> 2);
    return r | (g << 8) | (b << 16) | 0xFF000000u;
}

/* 16-entry palette for shared NFTR text ramps (exact match to web_lobby.c Pal 15) */
static uint16_t g_txt_pal[16];
static int      g_pal_inited = 0;

static const uint8_t QR_DARK[4]  = { 1, 1, 2, 3 };
static const uint8_t QR_GREEN[4] = { 4, 4, 5, 6 };
static const uint8_t QR_WHITE[4] = { 7, 7, 8, 9 };
static const uint8_t QR_MUTED[4] = { 10, 10, 11, 12 };
static const uint8_t QR_RED[4]   = { 13, 13, 14, 15 };

static void ensure_palettes(void) {
    if (g_pal_inited) return;
    g_pal_inited = 1;
    g_txt_pal[0]  = 0x0000;
    /* QR_DARK: crisp charcoal */
    g_txt_pal[1]  = q_rgb(152, 164, 158);
    g_txt_pal[2]  = q_rgb(84, 94, 88);
    g_txt_pal[3]  = q_rgb(28, 34, 30);
    /* QR_GREEN: exact Calc. Battle Title button emerald green (#009C39) & mint AA ramp */
    g_txt_pal[4]  = q_rgb(140, 231, 181);
    g_txt_pal[5]  = q_rgb(57, 181, 107);
    g_txt_pal[6]  = q_rgb(0, 156, 57);
    /* QR_WHITE: crisp white on emerald/crimson buttons */
    g_txt_pal[7]  = q_rgb(212, 236, 224);
    g_txt_pal[8]  = q_rgb(240, 250, 245);
    g_txt_pal[9]  = q_rgb(255, 255, 255);
    /* QR_MUTED: smooth dark grey */
    g_txt_pal[10] = q_rgb(164, 176, 170);
    g_txt_pal[11] = q_rgb(122, 136, 128);
    g_txt_pal[12] = q_rgb(82, 98, 90);
    /* QR_RED: vibrant crimson */
    g_txt_pal[13] = q_rgb(240, 164, 172);
    g_txt_pal[14] = q_rgb(232, 84, 96);
    g_txt_pal[15] = q_rgb(216, 24, 42);
}

/* ---- Action Queue & Overlay State ---- */

#define Q_ACT_CAP 8

typedef struct QAction {
    int  type;
    char arg[24];
} QAction;

typedef struct GameQueueState {
    int      open;
    int      editNameMode;
    int      tabInGame;      /* 1 = slide into persistent right-edge tab; 0 = Main Menu only */
    int      tabY;           /* Persistent right-edge tab Y [Q_TAB_MIN_Y..Q_TAB_MAX_Y], default Q_TITLE_Y (3) */
    int      slidePhase;     /* 0 = Title button, 1..Q_SLIDE_MAX-1 = sliding right & morphing, Q_SLIDE_MAX = docked right tab */
    int      wasTitleReady;  /* 1 once SCENE_TITLE finished fade-in (distinguishes fade-out from boot fade-in) */
    int      titleIdleFrames;/* consecutive idle (g_FadeMode==0) frames on SCENE_TITLE before allowing slide-out */
    int      phase;
    int      questionCount;
    int      playerCount;
    int      elapsedSec;
    int      autoDeclineSec;
    int      autoDeclineTotalSec;
    int      matchFoundSeq;
    int      seenMatchFoundSeq;
    int      rttMs;
    char     playerName[16];
    char     statusMsg[96];

    /* Inline DS name keypad state */
    char     editBuf[16];
    int      editLen;
    int      editUpper;
    int      editDigits;

    /* Vertical right-edge tab drag state (Android bubble-style vertical drag) */
    int      tabTouchActive;
    int      tabDragging;
    int      tabTouchStartY;
    int      tabDragStartTabY;

    /* Touch edge detection, swallow-until-release, press feedback & animation tick */
    int      prevRawDown;
    int      swallowUntilRelease;
    int      pressId;
    int      pressTimer;
    uint32_t animTick;

    /* Outbound C -> transport ring buffer */
    QAction  queue[Q_ACT_CAP];
    int      qHead;
    int      qTail;
    char     lastPoppedArg[24];
} GameQueueState;

static GameQueueState g_q;

/* Spacious name keypad pages (matching web_lobby.c 1:1) */
static const char *const Q_ALPHA_UPPER[4] = {
    "ABCDEFG",
    "HIJKLMN",
    "OPQRSTU",
    "VWXYZ",
};
static const char *const Q_ALPHA_LOWER[4] = {
    "abcdefg",
    "hijklmn",
    "opqrstu",
    "vwxyz",
};
static const char *const Q_DIGIT_ROWS[3] = {
    "12345",
    "67890",
    "-_.!?",
};

/* ---- Utility Helpers ---- */

static void q_copy_str(char *dst, size_t cap, const char *src) {
    size_t i = 0;
    if (!dst || cap == 0) return;
    if (src) {
        while (src[i] != '\0' && i + 1 < cap) {
            dst[i] = src[i];
            i++;
        }
    }
    dst[i] = '\0';
}

static void q_enqueue(int type, const char *arg) {
    int nextTail = (g_q.qTail + 1) % Q_ACT_CAP;
    if (nextTail == g_q.qHead) {
        g_q.qHead = (g_q.qHead + 1) % Q_ACT_CAP;
    }
    g_q.queue[g_q.qTail].type = type;
    q_copy_str(g_q.queue[g_q.qTail].arg, sizeof(g_q.queue[g_q.qTail].arg), arg ? arg : "");
    g_q.qTail = nextTail;
}

static inline int q_hit(int px, int py, int x, int y, int w, int h) {
    return (px >= x && px < x + w && py >= y && py < y + h);
}

static void q_press(int id, int sfx) {
    g_q.pressId = id;
    g_q.pressTimer = 7;
    if (sfx >= 0) Audio_PlaySfx(sfx);
}

static const char *mode_from_count(int qc) {
    if (qc == 50) return "calc50";
    if (qc == 100) return "calc100";
    return "calc30";
}

static void format_elapsed(int sec, char *out, size_t cap) {
    int m, s;
    if (sec < 0) sec = 0;
    m = sec / 60;
    s = sec % 60;
    snprintf(out, cap, "%d:%02d", m, s);
}

/* Smooth cubic ease-in-out on [0..Q_SLIDE_MAX] -> [0..256] fixed-point */
static int ease_in_out_slide(int step) {
    int half = Q_SLIDE_MAX / 2;
    int denom = half * half * half;
    if (step <= 0) return 0;
    if (step >= Q_SLIDE_MAX) return 256;
    if (step <= half) {
        return (step * step * step * 128) / denom;
    }
    {
        int u = Q_SLIDE_MAX - step;
        return 256 - ((u * u * u * 128) / denom);
    }
}

static int clamp_tab_y(int y) {
    if (y < Q_TAB_MIN_Y) return Q_TAB_MIN_Y;
    if (y > Q_TAB_MAX_Y) return Q_TAB_MAX_Y;
    return y;
}

/* ---- Scene Placement Classifier ---- */

static int is_active_minigame_scene(int scene) {
    switch (scene) {
    case SCENE_CALC_100:
    case SCENE_CALC_20:
    case SCENE_CALC_100_HARD:
    case SCENE_VOICE_CALC:
    case SCENE_CALC_VARIANT_14:
    case SCENE_CALC_VARIANT_15:
    case SCENE_CALC_VARIANT_16:
    case SCENE_CALC_VARIANT_17:
    case SCENE_READING_ALOUD:
    case SCENE_READING_ALOUD_ALT:
    case SCENE_READING_CREDITS_0:
    case SCENE_READING_CREDITS_1:
    case SCENE_READING_CREDITS_2:
    case SCENE_READING_CREDITS_3:
    case SCENE_READING_PREVIEW:
    case SCENE_STROOP_50_ALT:
    case SCENE_STROOP_20:
    case SCENE_STROOP_50:
    case SCENE_TRIANGLE_MATH_NORMAL:
    case SCENE_TRIANGLE_MATH_HARD:
    case SCENE_TRIANGLE_MATH_MODE2:
    case SCENE_TRIANGLE_MATH_MODE3:
    case SCENE_TRIANGLE_MATH_MODE4:
    case SCENE_TRIANGLE_MATH_MODE5:
    case SCENE_SPEED_COUNTING:
    case SCENE_CONNECT_MAZE_0:
    case SCENE_CONNECT_MAZE_1:
    case SCENE_WORD_MEMORY:
    case SCENE_SYLLABLE_COUNT:
    case SCENE_LOW_TO_HIGH:
    case SCENE_NUMBER_CRUNCHER:
    case SCENE_HEAD_COUNT_NORMAL:
    case SCENE_HEAD_COUNT_HARD:
    case SCENE_DRAWING_QUIZ_NEW:
    case SCENE_DRAWING_QUIZ_REVIEW:
    case SCENE_DRAWING_QUIZ_ALT:
    case SCENE_TIME_LAPSE:
    case SCENE_COUNTDOWN:
    case SCENE_SUDOKU_PLAY:
    case SCENE_SUDOKU_QUICK_PLAY:
    case SCENE_SIGNATURE_ENTRY:
    case SCENE_SIGNATURE_ENTRY_ALT:
    case SCENE_OPTION_SIGNATURE:
    case SCENE_STAMP_DESIGN:
        return 1;
    default:
        return 0;
    }
}

static int is_always_forbidden_scene(void) {
    int sc = g_CurSceneId;
    if (sc == SCENE_NONE ||
        sc == SCENE_LOGO_NINTENDO ||
        sc == SCENE_LOGO_COPYRIGHT ||
        sc == SCENE_LOGO_CAUTION ||
        sc == SCENE_EMPTY ||
        sc == SCENE_SOFT_RESET ||
        sc == SCENE_WIRELESS_MENU ||
        sc == SCENE_WIRELESS_VS_HOST ||
        sc == SCENE_WIRELESS_VS_WAIT ||
        sc == SCENE_WIRELESS_VS_LOBBY ||
        sc == SCENE_WIRELESS_DEMO_HOST) {
        return 1;
    }
    if (WebNet_IsOnlineActive() != 0 &&
        (sc == SCENE_COUNTDOWN || sc == SCENE_CALC_100 || sc == SCENE_RESULT)) {
        return 1;
    }
    return 0;
}

static int compute_anchor_kind(void) {
    if (is_always_forbidden_scene()) {
        return ANCHOR_HIDDEN;
    }
    if (g_CurSceneId == SCENE_TITLE) {
        return ANCHOR_TITLE_HEADER;
    }
    /* Outside Title: visible as persistent right-edge tab when tabInGame is enabled */
    if (!g_q.tabInGame) {
        return ANCHOR_HIDDEN;
    }
    return ANCHOR_RIGHT_TAB;
}

static int right_tab_display_count(int totalWaiting) {
    if (g_q.phase == QUI_PHASE_MATCH_FOUND || g_q.phase == QUI_PHASE_MISSED) {
        return 0; /* Always shows '!' */
    }
    if (g_q.phase == QUI_PHASE_QUEUED || g_q.phase == QUI_PHASE_CONNECTING) {
        int c = (g_q.playerCount > totalWaiting) ? g_q.playerCount : totalWaiting;
        return (c >= 1) ? c : 1;
    }
    return (totalWaiting >= 1) ? totalWaiting : 0;
}

static int current_tab_width(int totalWaiting) {
    int cnt = right_tab_display_count(totalWaiting);
    if (cnt > 0) {
        char cntStr[8];
        int numW, iconW;
        snprintf(cntStr, sizeof(cntStr), "%d", cnt);
        numW = WebUi_MeasureTextShared(cntStr);
        iconW = (cnt >= 2) ? 13 : 9;
        /* Dynamically sized from exact NFTR digit width + 3px gap + person icon + balanced margins:
         * e.g. '1' (narrow) < '2' < '11' < '12' */
        return 7 + numW + 3 + iconW + 5;
    }
    return 22;
}

static int title_tab_width(int totalWaiting) {
    int tabW = current_tab_width(totalWaiting);
    int w;
    if (g_q.phase == QUI_PHASE_MATCH_FOUND) {
        char secStr[16];
        int sec = g_q.autoDeclineSec > 0 ? g_q.autoDeclineSec : 1;
        snprintf(secStr, sizeof(secStr), "JOIN %ds", sec);
        w = tabW + WebUi_MeasureTextShared(secStr) + 8;
    } else if (g_q.phase == QUI_PHASE_MISSED) {
        w = tabW + WebUi_MeasureTextShared("Missed") + 8;
    } else if (g_q.phase == QUI_PHASE_QUEUED || g_q.phase == QUI_PHASE_CONNECTING) {
        char modeStr[12];
        char timeStr[12];
        snprintf(modeStr, sizeof(modeStr), "x%d", g_q.questionCount);
        if (g_q.phase == QUI_PHASE_CONNECTING) {
            snprintf(timeStr, sizeof(timeStr), "...");
        } else {
            format_elapsed(g_q.elapsedSec, timeStr, sizeof(timeStr));
        }
        w = tabW + WebUi_MeasureTextShared(modeStr) + 5 + WebUi_MeasureTextShared(timeStr) + 8;
    } else if (totalWaiting >= 1) {
        w = tabW + WebUi_MeasureTextShared("Queue") + 8;
    } else {
        /* "Queue" + 6px + 12px 3-bar signal */
        w = 6 + WebUi_MeasureTextShared("Queue") + 6 + 12 + 8;
    }
    if (w < 76) w = 76;
    if (w > 104) w = 104;
    return w;
}

static int get_toggle_rect_for_anchor(int anchor, int *x, int *y, int *w, int *h) {
    if (anchor == ANCHOR_TITLE_HEADER) {
        int onlineOk = -1;
        int waits[3] = { 0, 0, 0 };
        uint32_t qVer = 0;
        int tw;
        WebNet_GetQueueCounts(&onlineOk, waits, &qVer);
        tw = title_tab_width((onlineOk == 1) ? (waits[0] + waits[1] + waits[2]) : 0);
        *x = 192 - tw; *y = Q_TITLE_Y; *w = tw; *h = Q_PILL_H;
        return 1;
    }
    if (anchor == ANCHOR_RIGHT_TAB) {
        int onlineOk = -1;
        int waits[3] = { 0, 0, 0 };
        uint32_t qVer = 0;
        int tw;
        WebNet_GetQueueCounts(&onlineOk, waits, &qVer);
        tw = current_tab_width((onlineOk == 1) ? (waits[0] + waits[1] + waits[2]) : 0);
        *x = 192 - tw;
        *y = clamp_tab_y(g_q.tabY);
        *w = tw;
        *h = Q_PILL_H;
        return 1;
    }
    *x = 0; *y = 0; *w = 0; *h = 0;
    return 0;
}

/* ---- Framebuffer Pixel Sink (192x256 Portrait -> 256x192 DS Screen) ---- */

typedef struct DrawCtx {
    uint8_t *fbMain;
    uint8_t *fbSub;
    int      isMain;
    int      useClip;
    int      clipMinX;
    int      clipMaxX;
    int      clipMinY;
    int      clipMaxY;
    int      alpha256; /* 0 or >=256 = opaque; 1..255 = alpha blend over existing pixel */
    uint16_t masterBright; /* Optional DS MASTER_BRIGHT register applied during Title fade-in */
} DrawCtx;

static inline uint16_t q_apply_master_bright(uint16_t c, uint16_t mb) {
    uint32_t mode = (mb >> 14) & 3u;
    uint32_t factor = mb & 0x1Fu;
    uint32_t r, g, b;
    if (mode == 0u || factor == 0u) return c;
    if (factor > 16u) factor = 16u;
    r = c & 0x1Fu;
    g = (c >> 5) & 0x1Fu;
    b = (c >> 10) & 0x1Fu;
    if (mode == 1u) {
        r += ((31u - r) * factor) >> 4;
        g += ((31u - g) * factor) >> 4;
        b += ((31u - b) * factor) >> 4;
    } else if (mode == 2u) {
        r -= (r * factor) >> 4;
        g -= (g * factor) >> 4;
        b -= (b * factor) >> 4;
    }
    if (r > 31u) r = 31u;
    if (g > 31u) g = 31u;
    if (b > 31u) b = 31u;
    return (uint16_t)(r | (g << 5) | (b << 10));
}

static inline void fb_put_px_alpha(uint8_t *fb, int px, int py, uint16_t rgb555, int alpha256) {
    int dx, dy;
    uint32_t *dst;
    uint32_t rgba;
    if (!fb || px < 0 || px >= 192 || py < 0 || py >= 256) return;
    if (g_IsLeftHanded != 0) {
        dx = py;
        dy = 191 - px;
    } else {
        dx = 255 - py;
        dy = px;
    }
    dst = (uint32_t *)fb;
    rgba = q_rgb555_to_rgba(rgb555);
    if (alpha256 <= 0 || alpha256 >= 256) {
        dst[dy * 256 + dx] = rgba;
    } else {
        uint32_t bg = dst[dy * 256 + dx];
        uint32_t inv = (uint32_t)(256 - alpha256);
        uint32_t a   = (uint32_t)alpha256;
        uint32_t r = (((rgba & 0xFFu) * a) + ((bg & 0xFFu) * inv)) >> 8;
        uint32_t g = ((((rgba >> 8) & 0xFFu) * a) + (((bg >> 8) & 0xFFu) * inv)) >> 8;
        uint32_t b = ((((rgba >> 16) & 0xFFu) * a) + (((bg >> 16) & 0xFFu) * inv)) >> 8;
        dst[dy * 256 + dx] = r | (g << 8) | (b << 16) | 0xFF000000u;
    }
}

static inline void q_put_px_ctx(DrawCtx *dc, int isMain, int px, int py, uint16_t rgb555) {
    if (dc->useClip &&
        (px < dc->clipMinX || px > dc->clipMaxX || py < dc->clipMinY || py > dc->clipMaxY)) {
        return;
    }
    if (dc->masterBright != 0u) {
        rgb555 = q_apply_master_bright(rgb555, dc->masterBright);
    }
    fb_put_px_alpha(isMain ? dc->fbMain : dc->fbSub, px, py, rgb555, dc->alpha256);
}

static void q_fill_rect(DrawCtx *dc, int isMain, int x, int y, int w, int h, uint16_t c) {
    uint8_t *fb = isMain ? dc->fbMain : dc->fbSub;
    int ix, iy;
    if (!fb || w <= 0 || h <= 0) return;
    for (iy = y; iy < y + h; iy++) {
        for (ix = x; ix < x + w; ix++) {
            q_put_px_ctx(dc, isMain, ix, iy, c);
        }
    }
}

/* Softly wash a DS screen toward paper white behind the Main modal card */
static void q_dim_screen_white(uint8_t *fb) {
    uint32_t i;
    if (!fb) return;
    for (i = 0; i < 256u * 192u; i++) {
        uint8_t *p = &fb[i * 4u];
        p[0] = (uint8_t)((p[0] * 3 + 242 * 5) / 8);
        p[1] = (uint8_t)((p[1] * 3 + 248 * 5) / 8);
        p[2] = (uint8_t)((p[2] * 3 + 245 * 5) / 8);
        p[3] = 255u;
    }
}

static void q_nftr_set_px(void *ctx, int px, int py, uint8_t colorIdx) {
    DrawCtx *dc = (DrawCtx *)ctx;
    if (!dc || colorIdx == 0 || colorIdx >= 16) return;
    q_put_px_ctx(dc, dc->isMain, px, py, g_txt_pal[colorIdx]);
}

/* ---- Authentic Brain Age Shape & Straight-Down-Only Shadow Primitives ---- */

/* Exact 5px-radius Brain Age rounded pill silhouette */
static void q_fill_pill(DrawCtx *dc, int isMain, int x, int y, int w, int h, uint16_t c) {
    if (w < 12 || h < 12) {
        q_fill_rect(dc, isMain, x, y, w, h, c);
        return;
    }
    q_fill_rect(dc, isMain, x + 5, y,     w - 10, h,      c);
    q_fill_rect(dc, isMain, x + 3, y + 1, w - 6,  h - 2,  c);
    q_fill_rect(dc, isMain, x + 2, y + 2, w - 4,  h - 4,  c);
    q_fill_rect(dc, isMain, x + 1, y + 3, w - 2,  h - 6,  c);
    q_fill_rect(dc, isMain, x,     y + 5, w,      h - 10, c);
}

static void q_fill_pill_inset(DrawCtx *dc, int isMain, int x, int y, int w, int h, uint16_t c) {
    q_fill_rect(dc, isMain, x + 5, y + 2, w - 10, h - 4,  c);
    q_fill_rect(dc, isMain, x + 4, y + 3, w - 8,  h - 6,  c);
    q_fill_rect(dc, isMain, x + 3, y + 4, w - 6,  h - 8,  c);
    q_fill_rect(dc, isMain, x + 2, y + 5, w - 4,  h - 10, c);
}

static void q_fill_pill_inset3(DrawCtx *dc, int isMain, int x, int y, int w, int h, uint16_t c) {
    if (w < 14 || h < 14) {
        q_fill_pill_inset(dc, isMain, x, y, w, h, c);
        return;
    }
    q_fill_rect(dc, isMain, x + 6, y + 3, w - 12, h - 6,  c);
    q_fill_rect(dc, isMain, x + 4, y + 4, w - 8,  h - 8,  c);
    q_fill_rect(dc, isMain, x + 3, y + 5, w - 6,  h - 10, c);
}

/* Unified rounded Brain Age Queue pill used identically by BOTH the Title Queue button
 * and the persistent right-edge tab (5px corners, 2px outer border, optional 1px inner
 * white rim, straight-down ONLY dy=+3px drop shadow, ZERO outer halo). */
static void q_draw_queue_pill(DrawCtx *dc, int isMain, int x, int y, int w, int h,
                              uint16_t fill, uint16_t border, uint16_t innerHi,
                              uint16_t shadowCol, int pressed) {
    int by = pressed ? (y + 1) : y;
    if (!pressed) {
        q_fill_pill(dc, isMain, x, y + 3, w, h, shadowCol);
    }
    q_fill_pill(dc, isMain, x, by, w, h, border);
    if (innerHi != 0xFFFFu) {
        q_fill_pill_inset(dc, isMain, x, by, w, h, innerHi);
        q_fill_pill_inset3(dc, isMain, x, by, w, h, fill);
    } else {
        q_fill_pill_inset(dc, isMain, x, by, w, h, fill);
    }
}

/* Authentic Brain Age rounded pill button: straight-down ONLY (dx=0, dy=+3px) #BDBDBD shadow */
static void q_draw_pill_btn(DrawCtx *dc, int isMain, int x, int y, int w, int h,
                            uint16_t fill, uint16_t border, int pressed, int shadow) {
    int by = pressed ? (y + 2) : y;
    if (shadow && !pressed) {
        q_fill_pill(dc, isMain, x, y + 3, w, h, q_rgb(189, 189, 189));
    }
    q_fill_pill(dc, isMain, x, by, w, h, border);
    q_fill_pill_inset(dc, isMain, x, by, w, h, fill);
}

/* Authentic two-tone Brain Age card: straight-down ONLY (dx=0, dy=+4px) #BDBDBD shadow */
static void q_draw_twotone_card(DrawCtx *dc, int isMain, int x, int y, int w, int h, int topH,
                                uint16_t topFill, uint16_t botFill, uint16_t border, int shadow) {
    if (shadow) {
        q_fill_pill(dc, isMain, x, y + 4, w, h, q_rgb(189, 189, 189));
    }
    q_fill_pill(dc, isMain, x, y, w, h, border);
    q_fill_pill_inset(dc, isMain, x, y, w, h, botFill);
    q_fill_rect(dc, isMain, x + 5, y + 2, w - 10, 1,        topFill);
    q_fill_rect(dc, isMain, x + 4, y + 3, w - 8,  1,        topFill);
    q_fill_rect(dc, isMain, x + 3, y + 4, w - 6,  1,        topFill);
    q_fill_rect(dc, isMain, x + 2, y + 5, w - 4,  topH - 3, topFill);
    q_fill_rect(dc, isMain, x + 2, y + topH + 2, w - 4, 1,  border);
}

/* Authentic sharp-rect DS header button: STRAIGHT-DOWN ONLY (dx=0, dy=+2px) tinted belt shadow */
static void q_draw_header_btn(DrawCtx *dc, int isMain, int x, int y, int w, int h,
                              uint16_t fill, uint16_t border, uint16_t innerHi,
                              uint16_t beltShadow, int pressed) {
    int by = pressed ? (y + 1) : y;
    if (!pressed) {
        q_fill_rect(dc, isMain, x, y + h, w, 2, beltShadow);
    }
    q_fill_rect(dc, isMain, x, by, w, h, border);
    if (innerHi != 0xFFFFu) {
        q_fill_rect(dc, isMain, x + 1, by + 1, w - 2, h - 2, innerHi);
        q_fill_rect(dc, isMain, x + 2, by + 2, w - 4, h - 4, fill);
    } else {
        q_fill_rect(dc, isMain, x + 1, by + 1, w - 2, h - 2, fill);
    }
}

/* Compact 2px-rounded keypad key */
static void q_draw_key(DrawCtx *dc, int isMain, int x, int y, int w, int h,
                       uint16_t fill, uint16_t border) {
    q_fill_rect(dc, isMain, x + 2, y, w - 4, h, border);
    q_fill_rect(dc, isMain, x + 1, y + 1, w - 2, h - 2, border);
    q_fill_rect(dc, isMain, x, y + 2, w, h - 4, border);
    q_fill_rect(dc, isMain, x + 2, y + 2, w - 4, h - 4, fill);
}

/* ---- Crisp DS Pixel Icons (Baseline-Matched to general_eu_14.NFTR 11px Cap Height) ---- */

/* 3-bar Nintendo DS wireless signal icon (12x10 px, bottom at y+9) */
static void q_draw_signal(DrawCtx *dc, int isMain, int x, int y, int bars,
                          uint16_t litCol, uint16_t dimCol) {
    int i;
    for (i = 0; i < 3; i++) {
        int bh = 4 + i * 3; /* 4, 7, 10 */
        int bx = x + i * 4;
        int by = y + (10 - bh);
        q_fill_rect(dc, isMain, bx, by, 3, bh, (i < bars) ? litCol : dimCol);
    }
}

/* Crisp 9x11 single-person silhouette (rounded 5x5 head + 1px neck gap + rounded 9x5 shoulders) */
static void q_draw_person_one(DrawCtx *dc, int isMain, int x, int y, uint16_t col) {
    /* Head (y..y+4) */
    q_fill_rect(dc, isMain, x + 3, y + 0, 3, 1, col);
    q_fill_rect(dc, isMain, x + 2, y + 1, 5, 3, col);
    q_fill_rect(dc, isMain, x + 3, y + 4, 3, 1, col);
    /* 1px crisp neck gap at y+5 */
    /* Rounded shoulders & torso (y+6..y+10) */
    q_fill_rect(dc, isMain, x + 2, y + 6, 5, 1, col);
    q_fill_rect(dc, isMain, x + 1, y + 7, 7, 1, col);
    q_fill_rect(dc, isMain, x + 0, y + 8, 9, 3, col);
}

/* Crisp 13x11 multi-person silhouette (two clearly rounded figures with 1px cutout keyline):
 * Rear figure sits 1px higher & behind on right with full curved right shoulder (never reads as 'i');
 * Front figure sits cleanly in foreground on left, flush with digit baseline. */
static void q_draw_person_multi(DrawCtx *dc, int isMain, int x, int y,
                                uint16_t frontCol, uint16_t backCol) {
    /* Rear person (cols 6..12, rows 0..9): 5x3 rounded head + 1px neck + 7x5 curved shoulders */
    q_fill_rect(dc, isMain, x + 8, y + 0, 3, 1, backCol);
    q_fill_rect(dc, isMain, x + 7, y + 1, 5, 2, backCol);
    q_fill_rect(dc, isMain, x + 8, y + 3, 3, 1, backCol);
    /* 1px neck gap at y+4 */
    q_fill_rect(dc, isMain, x + 7, y + 5, 4, 1, backCol);
    q_fill_rect(dc, isMain, x + 7, y + 6, 5, 1, backCol);
    q_fill_rect(dc, isMain, x + 8, y + 7, 5, 3, backCol);
    /* Front person (cols 0..6, rows 1..10): 5x4 rounded head + 1px neck + 7x4 rounded shoulders,
     * separated from rear person by a crisp 1px keyline at col 7 (rows 6..9)! */
    q_fill_rect(dc, isMain, x + 2, y + 1, 3, 1, frontCol);
    q_fill_rect(dc, isMain, x + 1, y + 2, 5, 3, frontCol);
    q_fill_rect(dc, isMain, x + 2, y + 5, 3, 1, frontCol);
    /* 1px neck gap at y+6 */
    q_fill_rect(dc, isMain, x + 2, y + 7, 3, 1, frontCol);
    q_fill_rect(dc, isMain, x + 1, y + 8, 5, 1, frontCol);
    q_fill_rect(dc, isMain, x + 0, y + 9, 7, 2, frontCol);
}

/* Small 5x5 round dot */
static void q_draw_dot(DrawCtx *dc, int isMain, int cx, int cy, uint16_t c) {
    q_fill_rect(dc, isMain, cx - 1, cy - 2, 3, 5, c);
    q_fill_rect(dc, isMain, cx - 2, cy - 1, 5, 3, c);
}

/* Small rounded badge pill (for "N Waiting" counts inside overlay) */
static void q_draw_mini_pill(DrawCtx *dc, int isMain, int x, int y, int w, int h,
                             uint16_t fill, uint16_t border) {
    q_fill_rect(dc, isMain, x + 2, y, w - 4, h, border);
    q_fill_rect(dc, isMain, x + 1, y + 1, w - 2, h - 2, border);
    q_fill_rect(dc, isMain, x, y + 2, w, h - 4, border);
    q_fill_rect(dc, isMain, x + 2, y + 1, w - 4, h - 2, fill);
    q_fill_rect(dc, isMain, x + 1, y + 2, w - 2, h - 4, fill);
}

/* 100% left/right AND top/bottom symmetrical 5x13 parentheses modeled on the
 * crisp top-right curve of general_eu_14.NFTR (row r == row 12-r; '(' mirrors ')'). */
static void q_draw_sym_paren(DrawCtx *dc, int isMain, int x, int y, int isRight,
                             const uint8_t ramp[4]) {
    static const uint8_t kRightParen[13][5] = {
        { 3, 3, 0, 0, 0 },
        { 0, 2, 3, 0, 0 },
        { 0, 0, 2, 3, 0 },
        { 0, 0, 1, 3, 2 },
        { 0, 0, 0, 3, 3 },
        { 0, 0, 0, 3, 3 },
        { 0, 0, 0, 3, 3 },
        { 0, 0, 0, 3, 3 },
        { 0, 0, 0, 3, 3 },
        { 0, 0, 1, 3, 2 },
        { 0, 0, 2, 3, 0 },
        { 0, 2, 3, 0, 0 },
        { 3, 3, 0, 0, 0 }
    };
    int r, c;
    for (r = 0; r < 13; r++) {
        for (c = 0; c < 5; c++) {
            uint8_t lvl = isRight ? kRightParen[r][c] : kRightParen[r][4 - c];
            if (lvl == 0) continue;
            q_put_px_ctx(dc, isMain, x + c, y + r, g_txt_pal[ramp[lvl]]);
        }
    }
}

/* ---- Rendering: Unified Rigid-Body Right-Edge Queue Tab ---- */

static void render_queue_pill_colors(int onlineOk, int totalWaiting, int pulse,
                                     uint16_t *outFill, uint16_t *outBorder,
                                     uint16_t *outInnerHi, const uint8_t **outRamp) {
    if (g_q.phase == QUI_PHASE_MATCH_FOUND) {
        *outFill    = pulse ? q_rgb(236, 20, 74) : q_rgb(16, 162, 78);
        *outBorder  = pulse ? q_rgb(168, 12, 50) : q_rgb(12, 118, 56);
        *outInnerHi = q_rgb(255, 255, 255);
        *outRamp    = QR_WHITE;
    } else if (g_q.phase == QUI_PHASE_MISSED) {
        *outFill    = q_rgb(255, 242, 206);
        *outBorder  = q_rgb(216, 24, 42);
        *outInnerHi = 0xFFFFu;
        *outRamp    = QR_RED;
    } else if (g_q.phase == QUI_PHASE_QUEUED || g_q.phase == QUI_PHASE_CONNECTING ||
               totalWaiting >= 1) {
        *outFill    = q_rgb(0, 156, 57);     /* Exact Calc. Battle emerald (#009C39) */
        *outBorder  = q_rgb(16, 132, 57);    /* Exact Calc. Battle deep green (#108439) */
        *outInnerHi = q_rgb(255, 255, 255);
        *outRamp    = QR_WHITE;
    } else {
        /* Exact Calc. Battle Title button palette: mint fill (#BDFFE7), soft green border (#63BD8C), emerald text (#009C39) */
        *outFill    = q_rgb(189, 255, 231);
        *outBorder  = q_rgb(99, 189, 140);
        *outInnerHi = 0xFFFFu;
        *outRamp    = (onlineOk == 0) ? QR_MUTED : QR_GREEN;
    }
}

/* Single rigid-body tab content: the compact docked badge sits permanently at the left
 * end of the tab (x..x+tabW), and the Title suffix sits cleanly to its right (x+tabW..)
 * so sliding the tab straight right into x=192 naturally hides the suffix off-screen! */
static void render_rigid_tab_content(DrawCtx *dc, int x, int y, int h, int tabW,
                                     int onlineOk, int totalWaiting,
                                     const uint8_t *txtRamp, int pulse, int oy) {
    int capH = WebUi_GetCapHeightShared();
    int pyTop = y + oy + (h - capH) / 2;
    int baseY = pyTop + capH;

    if (g_q.phase == QUI_PHASE_MATCH_FOUND) {
        char label[20];
        int sec = g_q.autoDeclineSec > 0 ? g_q.autoDeclineSec : 1;
        /* Docked left part: optically centered '!' inside [x+3 .. x+tabW] */
        WebUi_DrawSingleGlyphOpticallyCenteredShared(q_nftr_set_px, dc,
                                                     x + 3, y + oy, tabW - 3, h,
                                                     '!', txtRamp);
        /* Title suffix at x + tabW: slides physically off-screen past x=192 when docked! */
        snprintf(label, sizeof(label), "JOIN %ds", sec);
        WebUi_DrawTextShared(q_nftr_set_px, dc, x + tabW, pyTop, label, txtRamp);
        return;
    }

    if (g_q.phase == QUI_PHASE_MISSED) {
        WebUi_DrawSingleGlyphOpticallyCenteredShared(q_nftr_set_px, dc,
                                                     x + 3, y + oy, tabW - 3, h,
                                                     '!', txtRamp);
        WebUi_DrawTextShared(q_nftr_set_px, dc, x + tabW, pyTop, "Missed", txtRamp);
        return;
    }

    {
        int cnt = right_tab_display_count(totalWaiting);
        if (cnt > 0) {
            char cntStr[8];
            int numW;
            snprintf(cntStr, sizeof(cntStr), "%d", cnt);
            numW = WebUi_MeasureTextShared(cntStr);

            /* Docked left part at x+7: "<N>" + 3px + [person(s) icon] */
            WebUi_DrawTextShared(q_nftr_set_px, dc, x + 7, pyTop, cntStr, txtRamp);
            if (cnt >= 2) {
                q_draw_person_multi(dc, 0, x + 7 + numW + 3, baseY - 11,
                                    q_rgb(255, 255, 255), q_rgb(186, 242, 206));
            } else {
                q_draw_person_one(dc, 0, x + 7 + numW + 3, baseY - 11, q_rgb(255, 255, 255));
            }

            /* Subtle live pulse dot in top-left face when user is actively queued */
            if ((g_q.phase == QUI_PHASE_QUEUED || g_q.phase == QUI_PHASE_CONNECTING) && pulse) {
                q_fill_rect(dc, 0, x + 5, y + 4 + oy, 2, 2, q_rgb(255, 242, 148));
            }

            /* Title suffix at x + tabW: slides 100% physically off-screen past x=192 when docked! */
            if (g_q.phase == QUI_PHASE_QUEUED || g_q.phase == QUI_PHASE_CONNECTING) {
                char modeStr[12];
                char timeStr[12];
                int mw;
                snprintf(modeStr, sizeof(modeStr), "x%d", g_q.questionCount);
                if (g_q.phase == QUI_PHASE_CONNECTING) {
                    snprintf(timeStr, sizeof(timeStr), "...");
                } else {
                    format_elapsed(g_q.elapsedSec, timeStr, sizeof(timeStr));
                }
                mw = WebUi_MeasureTextShared(modeStr);
                WebUi_DrawTextShared(q_nftr_set_px, dc, x + tabW, pyTop, modeStr, txtRamp);
                WebUi_DrawTextShared(q_nftr_set_px, dc, x + tabW + mw + 5, pyTop, timeStr, txtRamp);
            } else {
                WebUi_DrawTextShared(q_nftr_set_px, dc, x + tabW, pyTop, "Queue", txtRamp);
            }
            return;
        }
    }

    /* Idle, 0 waiting: 'Q' stays 100% rigidly anchored at x+6 while "ueue" + [signal]
     * slide rigidly right and softly dissolve over slidePhase 8..18 before reaching x=192! */
    {
        int qw = WebUi_MeasureTextShared("Queue");
        int ueW = WebUi_MeasureTextShared("ueue");
        int advQ = qw - ueW;
        int suffixAlpha = 256;
        uint16_t sigLit = (onlineOk == 0) ? q_rgb(150, 162, 156) : q_rgb(0, 156, 57);
        uint16_t sigDim = q_rgb(140, 231, 181);

        /* Always crisp opaque 'Q' at x+6 (lands optically centered inside 22px docked tab) */
        WebUi_DrawTextShared(q_nftr_set_px, dc, x + 6, pyTop, "Q", txtRamp);

        if (g_q.slidePhase >= 18) {
            suffixAlpha = 0;
        } else if (g_q.slidePhase > 8) {
            suffixAlpha = ((18 - g_q.slidePhase) * 256) / 10;
        }
        if (suffixAlpha > 0) {
            dc->alpha256 = suffixAlpha;
            WebUi_DrawTextShared(q_nftr_set_px, dc, x + 6 + advQ, pyTop, "ueue", txtRamp);
            q_draw_signal(dc, 0, x + 6 + qw + 6, baseY - 10, (onlineOk == 0) ? 0 : 3, sigLit, sigDim);
            dc->alpha256 = 0;
        }
    }
}

/* ---- Rendering: Closed-State Rigid-Body Sliding Tab + Main Reading-Page Strip ---- */

static void render_closed_indicator(DrawCtx *dc, int anchor) {
    int pulse = ((g_q.animTick / 18u) & 1u) != 0u;
    int onlineOk = -1;
    int waits[3] = { 0, 0, 0 };
    uint32_t qVer = 0;
    int totalWaiting;

    WebNet_GetQueueCounts(&onlineOk, waits, &qVer);
    totalWaiting = (onlineOk == 1) ? (waits[0] + waits[1] + waits[2]) : 0;

    /* Pure rigid-body right-edge tab matching Quick Play / Daily Training / Sudoku / Calc. Battle:
     *   0          : Extended right-edge tab on Title orange header (x=192-titleW..192, y=3, h=25)
     *   1..27      : Slides rigidly straight right off the screen edge (no shrinking or reshaping!)
     *   Q_SLIDE_MAX: Docked right-edge tab (x=192-tabW..192, y=g_q.tabY, h=25) */
    if (anchor == ANCHOR_TITLE_HEADER || (anchor == ANCHOR_RIGHT_TAB && g_q.tabInGame)) {
        int titleW = title_tab_width(totalWaiting);
        int tabW = current_tab_width(totalWaiting);
        int startX = 192 - titleW;
        int dockX = 192 - tabW;
        int dockY = clamp_tab_y(g_q.tabY);
        int ease = ease_in_out_slide(g_q.slidePhase);
        int curX = startX + (((dockX - startX) * ease) / 256);
        int curW = (192 - curX) + 6; /* Always extends flush past x=192, identical to Main Menu tabs */
        int curY = Q_TITLE_Y + (((dockY - Q_TITLE_Y) * ease) / 256);
        /* Never hide the drop shadow while touching/dragging the right-edge tab! */
        int pressed = (anchor == ANCHOR_TITLE_HEADER && g_q.pressId == 10);
        int oy = pressed ? 1 : 0;
        uint16_t fill, border, innerHi;
        const uint8_t *txtRamp;
        uint16_t shadowCol = (g_CurSceneId == SCENE_TITLE)
            ? q_rgb(184, 104, 0) /* warm amber straight-down shadow on Title orange header */
            : q_rgb(189, 189, 189); /* crisp neutral Brain Age straight-down shadow elsewhere */

        render_queue_pill_colors(onlineOk, totalWaiting, pulse, &fill, &border, &innerHi, &txtRamp);

        dc->isMain = 0;
        q_draw_queue_pill(dc, 0, curX, curY, curW, Q_PILL_H, fill, border, innerHi, shadowCol, pressed);

        /* Clip interior strictly to pill interior [curX+3 .. 191] so suffix slides cleanly off-screen */
        dc->useClip  = 1;
        dc->clipMinX = curX + 3;
        dc->clipMaxX = 191;
        dc->clipMinY = curY + 3 + oy;
        dc->clipMaxY = curY + Q_PILL_H - 4 + oy;

        render_rigid_tab_content(dc, curX, curY, Q_PILL_H, tabW, onlineOk, totalWaiting, txtRamp, pulse, oy);

        dc->useClip = 0;
        dc->alpha256 = 0;
    }

    /* Main (Reading) screen non-intrusive top status strip when actively queued / Match Found / Missed */
    if (g_q.phase == QUI_PHASE_MATCH_FOUND) {
        char secStr[12];
        int sec = g_q.autoDeclineSec > 0 ? g_q.autoDeclineSec : 1;
        int tot = g_q.autoDeclineTotalSec > 0 ? g_q.autoDeclineTotalSec : 20;
        int barW = (168 * sec) / tot;
        int capH = WebUi_GetCapHeightShared();
        int pyTop, parenY, prefixW, secW, totalW, tx;
        if (barW < 4) barW = 4;
        if (barW > 168) barW = 168;
        dc->isMain = 1;
        q_draw_pill_btn(dc, 1, 6, 2, 180, 28,
                        pulse ? q_rgb(236, 20, 74) : q_rgb(16, 162, 78),
                        pulse ? q_rgb(168, 12, 50) : q_rgb(12, 118, 56), 0, 1);
        snprintf(secStr, sizeof(secStr), "%ds", sec);
        /* Center vertically inside the crimson face above the yellow bar (y=4..24 = 21px tall),
         * with 100% left/right & top/bottom symmetrical 5x13 parentheses around the countdown! */
        pyTop = 4 + (21 - capH) / 2;
        parenY = pyTop + (capH - 13) / 2;
        prefixW = WebUi_MeasureTextShared("Match Found! ");
        secW = WebUi_MeasureTextShared(secStr);
        totalW = prefixW + 5 + 2 + secW + 2 + 5;
        tx = 6 + (180 - totalW) / 2;
        WebUi_DrawTextShared(q_nftr_set_px, dc, tx, pyTop, "Match Found! ", QR_WHITE);
        q_draw_sym_paren(dc, 1, tx + prefixW, parenY, 0, QR_WHITE);
        WebUi_DrawTextShared(q_nftr_set_px, dc, tx + prefixW + 7, pyTop, secStr, QR_WHITE);
        q_draw_sym_paren(dc, 1, tx + prefixW + 7 + secW + 2, parenY, 1, QR_WHITE);
        q_fill_rect(dc, 1, 12, 25, 168, 2, q_rgb(12, 92, 44));
        q_fill_rect(dc, 1, 12, 25, barW, 2, q_rgb(255, 242, 148));
    } else if ((g_q.phase == QUI_PHASE_QUEUED || g_q.phase == QUI_PHASE_CONNECTING) &&
               anchor == ANCHOR_RIGHT_TAB && is_active_minigame_scene(g_CurSceneId)) {
        char modeStr[16];
        char timeStr[16];
        int mw, tw, totalW, cx;
        int capH = WebUi_GetCapHeightShared();
        int pyTop = 3 + (22 - capH) / 2;
        int baseY = pyTop + capH;
        int bars = 1 + (int)((g_q.animTick / 16u) % 3u);
        dc->isMain = 1;
        q_draw_pill_btn(dc, 1, 8, 3, 176, 22, q_rgb(232, 252, 242), q_rgb(12, 118, 56), 0, 1);
        snprintf(modeStr, sizeof(modeStr), "Calc x%d", g_q.questionCount);
        if (g_q.phase == QUI_PHASE_CONNECTING) {
            snprintf(timeStr, sizeof(timeStr), "Joining...");
        } else {
            format_elapsed(g_q.elapsedSec, timeStr, sizeof(timeStr));
        }
        mw = WebUi_MeasureTextShared(modeStr);
        tw = WebUi_MeasureTextShared(timeStr);
        /* Clean single-gap spacing and unified crisp green text color */
        totalW = 12 + 6 + mw + 8 + tw;
        cx = 8 + (176 - totalW) / 2;
        q_draw_signal(dc, 1, cx, baseY - 10, bars, q_rgb(16, 162, 78), q_rgb(180, 220, 196));
        WebUi_DrawTextShared(q_nftr_set_px, dc, cx + 18, pyTop, modeStr, QR_GREEN);
        WebUi_DrawTextShared(q_nftr_set_px, dc, cx + 18 + mw + 8, pyTop, timeStr, QR_GREEN);
    } else if (g_q.phase == QUI_PHASE_MISSED && anchor == ANCHOR_RIGHT_TAB &&
               is_active_minigame_scene(g_CurSceneId)) {
        dc->isMain = 1;
        q_draw_pill_btn(dc, 1, 8, 3, 176, 22, q_rgb(255, 242, 206), q_rgb(216, 24, 42), 0, 1);
        WebUi_DrawTextCenteredShared(q_nftr_set_px, dc, 12, 3, 168, 22, "Match missed (!)", QR_RED);
    }
}

/* ---- Rendering: Open Dual-Screen In-Game DS Queue Overlay ---- */

static void render_open_main_card(DrawCtx *dc) {
    int onlineOk = -1;
    int waits[3] = { 0, 0, 0 };
    uint32_t qVer = 0;
    char buf[48];
    const uint16_t C_MINT_HDR  = q_rgb(189, 255, 230);
    const uint16_t C_MINT_BG   = q_rgb(232, 252, 242);
    const uint16_t C_MINT_HI   = q_rgb(196, 244, 218);
    const uint16_t C_GREEN_BTN = q_rgb(16, 162, 78);
    const uint16_t C_GREEN_DK  = q_rgb(12, 118, 56);
    const uint16_t C_RED_BTN   = q_rgb(236, 20, 74);
    const uint16_t C_CREAM     = q_rgb(255, 242, 206);
    const uint16_t C_WHITE     = q_rgb(255, 255, 255);
    const uint16_t C_GRAY_MID  = q_rgb(189, 189, 189);

    WebNet_GetQueueCounts(&onlineOk, waits, &qVer);

    q_dim_screen_white(dc->fbMain);
    dc->isMain = 1;

    if (g_q.editNameMode) {
        char disp[20];
        q_draw_twotone_card(dc, 1, 10, 32, 172, 188, 28, C_MINT_HDR, C_WHITE, C_GREEN_DK, 1);
        WebUi_DrawTextCenteredShared(q_nftr_set_px, dc, 14, 34, 164, 28, "Edit Name", QR_GREEN);
        WebUi_DrawTextCenteredShared(q_nftr_set_px, dc, 16, 72, 160, 18, "Display name", QR_DARK);
        WebUi_DrawTextCenteredShared(q_nftr_set_px, dc, 16, 90, 160, 18, "(up to 10 chars):", QR_MUTED);
        q_draw_pill_btn(dc, 1, 20, 118, 152, 38, C_MINT_HI, C_GREEN_BTN, 0, 0);
        if (g_q.editLen < 10) {
            snprintf(disp, sizeof(disp), "%s_", g_q.editBuf);
        } else {
            snprintf(disp, sizeof(disp), "%s", g_q.editBuf);
        }
        WebUi_DrawTextCenteredShared(q_nftr_set_px, dc, 24, 118, 144, 38, disp, QR_DARK);
        WebUi_DrawTextCenteredShared(q_nftr_set_px, dc, 16, 174, 160, 20, "Tap keys or type", QR_MUTED);
        return;
    }

    if (g_q.phase == QUI_PHASE_MATCH_FOUND) {
        int sec = g_q.autoDeclineSec > 0 ? g_q.autoDeclineSec : 1;
        int tot = g_q.autoDeclineTotalSec > 0 ? g_q.autoDeclineTotalSec : 20;
        int fillW = (140 * sec) / tot;
        if (fillW < 4) fillW = 4;
        if (fillW > 140) fillW = 140;

        q_draw_twotone_card(dc, 1, 10, 28, 172, 200, 30, C_GREEN_BTN, C_WHITE, C_GREEN_DK, 1);
        WebUi_DrawTextCenteredShared(q_nftr_set_px, dc, 14, 30, 164, 28, "Match Found!", QR_WHITE);

        q_draw_pill_btn(dc, 1, 20, 72, 152, 46, C_MINT_BG, C_GREEN_BTN, 0, 0);
        snprintf(buf, sizeof(buf), "Calc Battle x%d", g_q.questionCount);
        WebUi_DrawTextCenteredShared(q_nftr_set_px, dc, 24, 76, 144, 18, buf, QR_GREEN);
        snprintf(buf, sizeof(buf), "%d / 16 Players", g_q.playerCount > 0 ? g_q.playerCount : 2);
        WebUi_DrawTextCenteredShared(q_nftr_set_px, dc, 24, 96, 144, 18, buf, QR_DARK);

        q_draw_mini_pill(dc, 1, 24, 130, 144, 14, C_MINT_BG, C_GREEN_DK);
        q_fill_rect(dc, 1, 26, 132, fillW, 10, (sec <= 5) ? C_RED_BTN : C_GREEN_BTN);
        snprintf(buf, sizeof(buf), "%ds to join", sec);
        WebUi_DrawTextCenteredShared(q_nftr_set_px, dc, 20, 148, 152, 18, buf,
                                     (sec <= 5) ? QR_RED : QR_DARK);

        WebUi_DrawTextCenteredShared(q_nftr_set_px, dc, 18, 178, 156, 18, "Join now or stay", QR_MUTED);
        WebUi_DrawTextCenteredShared(q_nftr_set_px, dc, 18, 196, 156, 18, "in your solo game.", QR_MUTED);
        return;
    }

    if (g_q.phase == QUI_PHASE_MISSED) {
        q_draw_twotone_card(dc, 1, 10, 34, 172, 184, 30, C_CREAM, C_WHITE, C_RED_BTN, 1);
        WebUi_DrawTextCenteredShared(q_nftr_set_px, dc, 14, 36, 164, 28, "Match Missed", QR_RED);
        snprintf(buf, sizeof(buf), "Calc Battle x%d", g_q.questionCount);
        WebUi_DrawTextCenteredShared(q_nftr_set_px, dc, 18, 82, 156, 20, buf, QR_DARK);
        WebUi_DrawTextCenteredShared(q_nftr_set_px, dc, 18, 114, 156, 18, "Your solo game", QR_MUTED);
        WebUi_DrawTextCenteredShared(q_nftr_set_px, dc, 18, 132, 156, 18, "stayed safe!", QR_MUTED);
        WebUi_DrawTextCenteredShared(q_nftr_set_px, dc, 18, 166, 156, 18, "Tap Re-queue to", QR_GREEN);
        WebUi_DrawTextCenteredShared(q_nftr_set_px, dc, 18, 184, 156, 18, "jump back in.", QR_GREEN);
        return;
    }

    if (g_q.phase == QUI_PHASE_QUEUED || g_q.phase == QUI_PHASE_CONNECTING) {
        char tbuf[12];
        int bars = 1 + (int)((g_q.animTick / 16u) % 3u);
        format_elapsed(g_q.elapsedSec, tbuf, sizeof(tbuf));

        q_draw_twotone_card(dc, 1, 10, 28, 172, 200, 30, C_MINT_HDR, C_WHITE, C_GREEN_DK, 1);
        WebUi_DrawTextTruncatedShared(q_nftr_set_px, dc, 18, 30, 28, 132, "In Queue", QR_GREEN);
        q_draw_signal(dc, 1, 160, 39, bars, C_GREEN_BTN, C_GRAY_MID);

        q_draw_pill_btn(dc, 1, 20, 72, 152, 54, C_MINT_BG, C_GREEN_BTN, 0, 0);
        snprintf(buf, sizeof(buf), "Calc Battle x%d", g_q.questionCount);
        WebUi_DrawTextCenteredShared(q_nftr_set_px, dc, 24, 77, 144, 18, buf, QR_GREEN);
        if (g_q.phase == QUI_PHASE_CONNECTING) {
            snprintf(buf, sizeof(buf), "Connecting...");
        } else {
            snprintf(buf, sizeof(buf), "Time: %s  (%d/16)", tbuf,
                     g_q.playerCount > 0 ? g_q.playerCount : 1);
        }
        WebUi_DrawTextCenteredShared(q_nftr_set_px, dc, 24, 99, 144, 18, buf, QR_DARK);

        WebUi_DrawTextCenteredShared(q_nftr_set_px, dc, 18, 136, 156, 18, "Keep playing solo", QR_DARK);
        WebUi_DrawTextCenteredShared(q_nftr_set_px, dc, 18, 154, 156, 18, "while you wait!", QR_DARK);
        WebUi_DrawTextCenteredShared(q_nftr_set_px, dc, 18, 182, 156, 18, "We'll alert you", QR_MUTED);
        WebUi_DrawTextCenteredShared(q_nftr_set_px, dc, 18, 200, 156, 18, "when ready.", QR_MUTED);
        return;
    }

    /* IDLE / ERROR (starts cleanly at y=36 below the y=32 header band — zero near-tangent!) */
    q_draw_twotone_card(dc, 1, 10, 36, 172, 196, 30, C_MINT_HDR, C_WHITE, C_GREEN_DK, 1);
    WebUi_DrawTextTruncatedShared(q_nftr_set_px, dc, 18, 38, 28, 134, "Calc. Battle", QR_GREEN);
    q_draw_signal(dc, 1, 160, 47, (onlineOk == 0) ? 0 : 3, C_GREEN_BTN, C_GRAY_MID);

    WebUi_DrawTextCenteredShared(q_nftr_set_px, dc, 16, 76, 160, 18, "Queue anywhere!", QR_GREEN);
    WebUi_DrawTextCenteredShared(q_nftr_set_px, dc, 16, 98, 160, 18, "Play solo while", QR_DARK);
    WebUi_DrawTextCenteredShared(q_nftr_set_px, dc, 16, 116, 160, 18, "you wait!", QR_DARK);

    if (g_q.phase == QUI_PHASE_ERROR && g_q.statusMsg[0] != '\0') {
        q_draw_pill_btn(dc, 1, 18, 144, 156, 40, C_CREAM, C_RED_BTN, 0, 0);
        WebUi_DrawTextTruncatedShared(q_nftr_set_px, dc, 24, 144, 40, 144, g_q.statusMsg, QR_RED);
    } else {
        int totWait = (onlineOk == 1) ? (waits[0] + waits[1] + waits[2]) : 0;
        q_draw_pill_btn(dc, 1, 18, 144, 156, 40, C_MINT_BG, C_GRAY_MID, 0, 0);
        if (onlineOk == 1) {
            if (totWait > 0) {
                char cntStr[16];
                int capH = WebUi_GetCapHeightShared();
                int pyTop = 144 + (40 - capH) / 2;
                int baseY = pyTop + capH;
                int iw = (totWait >= 2) ? 13 : 9;
                int tw, totalW, cx;
                snprintf(cntStr, sizeof(cntStr), "%d waiting", totWait);
                tw = WebUi_MeasureTextShared(cntStr);
                totalW = iw + 5 + tw;
                cx = 18 + (156 - totalW) / 2;
                if (totWait >= 2) {
                    q_draw_person_multi(dc, 1, cx, baseY - 11, C_GREEN_BTN, q_rgb(104, 192, 138));
                } else {
                    q_draw_person_one(dc, 1, cx, baseY - 11, C_GREEN_BTN);
                }
                WebUi_DrawTextShared(q_nftr_set_px, dc, cx + iw + 5, pyTop, cntStr, QR_GREEN);
            } else {
                WebUi_DrawTextCenteredShared(q_nftr_set_px, dc, 22, 144, 148, 40, "Server Online", QR_GREEN);
            }
        } else if (onlineOk == 0) {
            WebUi_DrawTextCenteredShared(q_nftr_set_px, dc, 22, 144, 148, 40, "Server Offline", QR_RED);
        } else {
            WebUi_DrawTextCenteredShared(q_nftr_set_px, dc, 22, 144, 148, 40, "Checking server...", QR_MUTED);
        }
    }

    WebUi_DrawTextCenteredShared(q_nftr_set_px, dc, 18, 200, 156, 18, "Game paused", QR_MUTED);
}

static void render_open_sub_edit_name(DrawCtx *dc) {
    int r, c;
    char chStr[2] = { 0, 0 };
    const uint16_t C_MINT_HDR  = q_rgb(189, 255, 230);
    const uint16_t C_MINT_BG   = q_rgb(232, 252, 242);
    const uint16_t C_MINT_HI   = q_rgb(196, 244, 218);
    const uint16_t C_GREEN_BTN = q_rgb(16, 162, 78);
    const uint16_t C_GREEN_DK  = q_rgb(12, 118, 56);
    const uint16_t C_RED_BTN   = q_rgb(236, 20, 74);
    const uint16_t C_RED_DK    = q_rgb(168, 12, 50);
    const uint16_t C_CREAM     = q_rgb(255, 242, 206);
    const uint16_t C_WHITE     = q_rgb(255, 255, 255);
    const uint16_t C_GRAY_DK   = q_rgb(150, 162, 156);
    int pCancel = (g_q.pressId == 300);

    dc->isMain = 0;
    q_fill_rect(dc, 0, 0, 0, 192, 31, C_MINT_HDR);
    q_fill_rect(dc, 0, 0, 31, 192, 1, C_MINT_HI);
    q_fill_rect(dc, 0, 0, 32, 192, 224, C_WHITE);

    q_draw_header_btn(dc, 0, 4, 4, 64, 23,
                      pCancel ? C_RED_DK : C_RED_BTN, C_RED_DK, C_WHITE, C_GREEN_DK, pCancel);
    WebUi_DrawTextCenteredShared(q_nftr_set_px, dc, 4, 4 + pCancel, 64, 23, "Cancel", QR_WHITE);

    if (!g_q.editDigits) {
        const char *const *rows = g_q.editUpper ? Q_ALPHA_UPPER : Q_ALPHA_LOWER;
        for (r = 0; r < 3; r++) {
            int ky = 38 + r * 41;
            for (c = 0; c < 7; c++) {
                int kx = 6 + c * 26;
                int pressed = (g_q.pressId == 320 + r * 8 + c);
                q_draw_key(dc, 0, kx, ky, 24, 37,
                           pressed ? C_MINT_HI : C_WHITE, pressed ? C_GREEN_BTN : C_GRAY_DK);
                chStr[0] = rows[r][c];
                WebUi_DrawTextCenteredShared(q_nftr_set_px, dc, kx, ky, 24, 37, chStr, QR_DARK);
            }
        }
        for (c = 0; c < 5; c++) {
            int kx = 6 + c * 21;
            int pressed = (g_q.pressId == 320 + 24 + c);
            q_draw_key(dc, 0, kx, 161, 19, 37,
                       pressed ? C_MINT_HI : C_WHITE, pressed ? C_GREEN_BTN : C_GRAY_DK);
            chStr[0] = rows[3][c];
            WebUi_DrawTextCenteredShared(q_nftr_set_px, dc, kx, 161, 19, 37, chStr, QR_DARK);
        }
        q_draw_key(dc, 0, 113, 161, 36, 37,
                   (!g_q.editUpper) ? C_MINT_HI : C_WHITE, C_GREEN_DK);
        WebUi_DrawTextCenteredShared(q_nftr_set_px, dc, 113, 161, 36, 37, "a/A", QR_GREEN);
        q_draw_key(dc, 0, 151, 161, 35, 37, C_MINT_BG, C_GREEN_DK);
        WebUi_DrawTextCenteredShared(q_nftr_set_px, dc, 151, 161, 35, 37, "123", QR_DARK);
    } else {
        for (r = 0; r < 3; r++) {
            int ky = 38 + r * 41;
            for (c = 0; c < 5; c++) {
                int kx = 7 + c * 36;
                int pressed = (g_q.pressId == 350 + r * 6 + c);
                q_draw_key(dc, 0, kx, ky, 34, 37,
                           pressed ? C_MINT_HI : C_WHITE, pressed ? C_GREEN_BTN : C_GRAY_DK);
                chStr[0] = Q_DIGIT_ROWS[r][c];
                WebUi_DrawTextCenteredShared(q_nftr_set_px, dc, kx, ky, 34, 37, chStr, QR_DARK);
            }
        }
        q_draw_key(dc, 0, 7, 161, 86, 37, C_MINT_HI, C_GREEN_DK);
        WebUi_DrawTextCenteredShared(q_nftr_set_px, dc, 7, 161, 86, 37, "ABC", QR_GREEN);
        q_draw_key(dc, 0, 97, 161, 88, 37, (!g_q.editUpper) ? C_MINT_HI : C_WHITE, C_GREEN_DK);
        WebUi_DrawTextCenteredShared(q_nftr_set_px, dc, 97, 161, 88, 37,
                                     g_q.editUpper ? "Case: ABC" : "Case: abc", QR_GREEN);
    }

    {
        int pSp = (g_q.pressId == 302);
        int pDl = (g_q.pressId == 303);
        int pOk = (g_q.pressId == 301);
        q_draw_pill_btn(dc, 0, 6, 206, 62, 38, pSp ? C_MINT_HI : C_WHITE, C_GRAY_DK, pSp, 1);
        WebUi_DrawTextCenteredShared(q_nftr_set_px, dc, 6, 206 + (pSp ? 2 : 0), 62, 38, "Space", QR_DARK);
        q_draw_pill_btn(dc, 0, 74, 206, 48, 38, pDl ? C_CREAM : C_WHITE, C_RED_DK, pDl, 1);
        WebUi_DrawTextCenteredShared(q_nftr_set_px, dc, 74, 206 + (pDl ? 2 : 0), 48, 38, "Del", QR_RED);
        q_draw_pill_btn(dc, 0, 128, 206, 58, 38, pOk ? C_GREEN_DK : C_GREEN_BTN, C_GREEN_DK, pOk, 1);
        WebUi_DrawTextCenteredShared(q_nftr_set_px, dc, 128, 206 + (pOk ? 2 : 0), 58, 38, "OK", QR_WHITE);
    }
}

static void render_open_sub_panel(DrawCtx *dc) {
    int onlineOk = -1;
    int waits[3] = { 0, 0, 0 };
    uint32_t qVer = 0;
    char nameLabel[28];
    char buf[40];
    const uint16_t C_MINT_HDR  = q_rgb(189, 255, 230);
    const uint16_t C_MINT_BG   = q_rgb(232, 252, 242);
    const uint16_t C_MINT_HI   = q_rgb(196, 244, 218);
    const uint16_t C_MINT_BRD  = q_rgb(154, 216, 180);
    const uint16_t C_GREEN_BTN = q_rgb(16, 162, 78);
    const uint16_t C_GREEN_DK  = q_rgb(12, 118, 56);
    const uint16_t C_RED_BTN   = q_rgb(236, 20, 74);
    const uint16_t C_RED_DK    = q_rgb(168, 12, 50);
    const uint16_t C_CREAM     = q_rgb(255, 242, 206);
    const uint16_t C_WHITE     = q_rgb(255, 255, 255);
    const uint16_t C_GRAY_MID  = q_rgb(189, 189, 189);
    int pClose = (g_q.pressId == 100);
    int pName  = (g_q.pressId == 101);

    if (g_q.editNameMode) {
        render_open_sub_edit_name(dc);
        return;
    }

    WebNet_GetQueueCounts(&onlineOk, waits, &qVer);

    dc->isMain = 0;
    q_fill_rect(dc, 0, 0, 0, 192, 31, C_MINT_HDR);
    q_fill_rect(dc, 0, 0, 31, 192, 1, C_MINT_HI);
    q_fill_rect(dc, 0, 0, 32, 192, 224, C_WHITE);

    /* Header: Close (left, generous padding + soft mint-grey shadow) + Name (right, matching height) */
    {
        const uint16_t C_BELT_SHAD = q_rgb(142, 196, 174);
        q_draw_header_btn(dc, 0, 4, 4, 56, 23,
                          pClose ? C_RED_DK : C_RED_BTN, C_RED_DK, C_WHITE, C_BELT_SHAD, pClose);
        WebUi_DrawTextCenteredShared(q_nftr_set_px, dc, 4, 5 + pClose, 56, 22, "Close", QR_WHITE);

        snprintf(nameLabel, sizeof(nameLabel), "Name: %s", g_q.playerName);
        q_draw_header_btn(dc, 0, 64, 4, 124, 23,
                          pName ? C_CREAM : C_WHITE, C_GREEN_DK, 0xFFFFu, C_BELT_SHAD, pName);
        {
            int nw = WebUi_MeasureTextShared(nameLabel);
            if (nw <= 116) {
                WebUi_DrawTextCenteredShared(q_nftr_set_px, dc, 64, 5 + pName, 124, 22, nameLabel, QR_DARK);
            } else {
                WebUi_DrawTextTruncatedShared(q_nftr_set_px, dc, 69, 5 + pName, 22, 114, nameLabel, QR_DARK);
            }
        }
    }

    if (g_q.phase == QUI_PHASE_MATCH_FOUND) {
        int sec = g_q.autoDeclineSec > 0 ? g_q.autoDeclineSec : 1;
        int pJoin = (g_q.pressId == 200);
        int pDecl = (g_q.pressId == 201);

        q_draw_pill_btn(dc, 0, 12, 42, 168, 54, C_MINT_BG, C_GREEN_DK, 0, 0);
        WebUi_DrawTextCenteredShared(q_nftr_set_px, dc, 16, 47, 160, 20, "Match Ready!", QR_GREEN);
        snprintf(buf, sizeof(buf), "Calc x%d  (%d/16)", g_q.questionCount,
                 g_q.playerCount > 0 ? g_q.playerCount : 2);
        WebUi_DrawTextCenteredShared(q_nftr_set_px, dc, 16, 69, 160, 20, buf, QR_DARK);

        snprintf(buf, sizeof(buf), "Join Match (%ds)", sec);
        q_draw_pill_btn(dc, 0, 12, 110, 168, 48, pJoin ? C_GREEN_DK : C_GREEN_BTN, C_GREEN_DK, pJoin, 1);
        WebUi_DrawTextCenteredShared(q_nftr_set_px, dc, 14, 110 + (pJoin ? 2 : 0), 164, 48, buf, QR_WHITE);

        q_draw_pill_btn(dc, 0, 12, 172, 168, 40, pDecl ? C_CREAM : C_WHITE, C_RED_DK, pDecl, 1);
        WebUi_DrawTextCenteredShared(q_nftr_set_px, dc, 14, 172 + (pDecl ? 2 : 0), 164, 40, "Stay in Game", QR_RED);

        snprintf(buf, sizeof(buf), "Auto-skips in %ds", sec);
        WebUi_DrawTextCenteredShared(q_nftr_set_px, dc, 12, 224, 168, 20, buf, QR_MUTED);
        return;
    }

    if (g_q.phase == QUI_PHASE_MISSED) {
        int pReq = (g_q.pressId == 210);
        int pDis = (g_q.pressId == 211);

        q_draw_pill_btn(dc, 0, 12, 46, 168, 52, C_CREAM, C_RED_BTN, 0, 0);
        WebUi_DrawTextCenteredShared(q_nftr_set_px, dc, 16, 51, 160, 20, "Match Missed", QR_RED);
        snprintf(buf, sizeof(buf), "Calc Battle x%d", g_q.questionCount);
        WebUi_DrawTextCenteredShared(q_nftr_set_px, dc, 16, 73, 160, 20, buf, QR_DARK);

        snprintf(buf, sizeof(buf), "Re-queue x%d", g_q.questionCount);
        q_draw_pill_btn(dc, 0, 12, 114, 168, 44, pReq ? C_GREEN_DK : C_GREEN_BTN, C_GREEN_DK, pReq, 1);
        WebUi_DrawTextCenteredShared(q_nftr_set_px, dc, 14, 114 + (pReq ? 2 : 0), 164, 44, buf, QR_WHITE);

        q_draw_pill_btn(dc, 0, 12, 172, 168, 40, pDis ? C_MINT_BG : C_WHITE, C_GREEN_DK, pDis, 1);
        WebUi_DrawTextCenteredShared(q_nftr_set_px, dc, 14, 172 + (pDis ? 2 : 0), 164, 40, "Dismiss", QR_DARK);
        return;
    }

    if (g_q.phase == QUI_PHASE_QUEUED || g_q.phase == QUI_PHASE_CONNECTING) {
        char tbuf[12];
        int pLob  = (g_q.pressId == 220);
        int pKeep = (g_q.pressId == 221);
        int pLeav = (g_q.pressId == 222);
        format_elapsed(g_q.elapsedSec, tbuf, sizeof(tbuf));

        q_draw_pill_btn(dc, 0, 12, 40, 168, 50, C_MINT_BG, C_GREEN_DK, 0, 0);
        snprintf(buf, sizeof(buf), "Queued: Calc x%d", g_q.questionCount);
        WebUi_DrawTextCenteredShared(q_nftr_set_px, dc, 16, 44, 160, 20, buf, QR_GREEN);
        if (g_q.phase == QUI_PHASE_CONNECTING) {
            snprintf(buf, sizeof(buf), "Connecting...");
        } else {
            snprintf(buf, sizeof(buf), "%s  (%d/16)", tbuf, g_q.playerCount > 0 ? g_q.playerCount : 1);
        }
        WebUi_DrawTextCenteredShared(q_nftr_set_px, dc, 16, 66, 160, 20, buf, QR_DARK);

        q_draw_pill_btn(dc, 0, 14, 102, 164, 40, pLob ? C_GREEN_DK : C_GREEN_BTN, C_GREEN_DK, pLob, 1);
        WebUi_DrawTextCenteredShared(q_nftr_set_px, dc, 16, 102 + (pLob ? 2 : 0), 160, 40, "Open Lobby", QR_WHITE);

        q_draw_pill_btn(dc, 0, 14, 152, 164, 38, pKeep ? C_MINT_HI : C_WHITE, C_GREEN_DK, pKeep, 1);
        WebUi_DrawTextCenteredShared(q_nftr_set_px, dc, 16, 152 + (pKeep ? 2 : 0), 160, 38, "Keep Playing", QR_DARK);

        q_draw_pill_btn(dc, 0, 14, 200, 164, 38, pLeav ? C_CREAM : C_WHITE, C_RED_DK, pLeav, 1);
        WebUi_DrawTextCenteredShared(q_nftr_set_px, dc, 16, 200 + (pLeav ? 2 : 0), 160, 38, "Leave Queue", QR_RED);
        return;
    }

    /* IDLE / ERROR: Public Queue (x30 / x50 / x100) + Equal-Half Create/Join + Side Tab Pref
     * All cards aligned strictly to x=10, w=172 with uniform 8px vertical spacing! */
    WebUi_DrawTextCenteredShared(q_nftr_set_px, dc, 10, 34, 172, 14, "Public Queue", QR_MUTED);
    {
        static const char *const kLabels[3] = { "x30", "x50", "x100" };
        int capH = WebUi_GetCapHeightShared();
        int i;
        for (i = 0; i < 3; i++) {
            int y = 50 + i * 44; /* 50, 94, 138 (h=36 + 8px gap = 44px pitch) */
            int pressed = (g_q.pressId == 110 + i);
            int oy = pressed ? 2 : 0;
            int wcnt = (onlineOk == 1) ? waits[i] : 0;
            int pyTop = y + oy + (36 - capH) / 2;
            int baseY = pyTop + capH;

            q_draw_pill_btn(dc, 0, 10, y, 172, 36, pressed ? C_MINT_HI : C_WHITE, C_GREEN_DK, pressed, 1);
            WebUi_DrawTextTruncatedShared(q_nftr_set_px, dc, 22, y + oy, 36, 56, kLabels[i], QR_GREEN);

            if (onlineOk == 1 && wcnt > 0) {
                char cntStr[8];
                int cw, iw, pillW, pillX, innerX;
                snprintf(cntStr, sizeof(cntStr), "%d", wcnt);
                cw = WebUi_MeasureTextShared(cntStr);
                iw = (wcnt >= 2) ? 13 : 9;
                pillW = 8 + iw + 5 + cw + 8;
                if (pillW < 40) pillW = 40;
                pillX = 174 - pillW;
                q_draw_mini_pill(dc, 0, pillX, y + 6 + oy, pillW, 24, C_MINT_HI, C_MINT_BRD);
                innerX = pillX + (pillW - (iw + 5 + cw)) / 2;
                if (wcnt >= 2) {
                    q_draw_person_multi(dc, 0, innerX, baseY - 11, C_GREEN_BTN, q_rgb(104, 192, 138));
                } else {
                    q_draw_person_one(dc, 0, innerX, baseY - 11, C_GREEN_BTN);
                }
                WebUi_DrawTextShared(q_nftr_set_px, dc, innerX + iw + 5, pyTop, cntStr, QR_GREEN);
            } else if (onlineOk == 1) {
                int cw = WebUi_MeasureTextShared("0");
                int ix = 172 - (9 + 4 + cw);
                q_draw_person_one(dc, 0, ix, baseY - 11, q_rgb(176, 186, 180));
                WebUi_DrawTextShared(q_nftr_set_px, dc, ix + 13, pyTop, "0", QR_MUTED);
            } else {
                const char *st = (onlineOk == 0) ? "Offline" : "...";
                int tw = WebUi_MeasureTextShared(st);
                WebUi_DrawTextShared(q_nftr_set_px, dc, 172 - tw, pyTop, st, QR_MUTED);
            }
        }
    }

    /* Private Match row: equal 82px halves aligned strictly to x=10..182 (8px center gap, 8px vertical gap) */
    {
        int pCr = (g_q.pressId == 120);
        int pJn = (g_q.pressId == 121);
        q_draw_pill_btn(dc, 0, 10, 182, 82, 30, pCr ? C_MINT_HI : C_MINT_BG, C_GREEN_DK, pCr, 1);
        WebUi_DrawTextCenteredShared(q_nftr_set_px, dc, 12, 182 + (pCr ? 2 : 0), 78, 30, "Create", QR_DARK);

        q_draw_pill_btn(dc, 0, 100, 182, 82, 30, pJn ? C_MINT_HI : C_MINT_BG, C_GREEN_DK, pJn, 1);
        WebUi_DrawTextCenteredShared(q_nftr_set_px, dc, 102, 182 + (pJn ? 2 : 0), 78, 30, "Join", QR_DARK);
    }

    /* In-game preference toggle: aligned strictly to x=10..182, same 30px height, 8px gap */
    {
        int pPref = (g_q.pressId == 122);
        const char *prefLabel = g_q.tabInGame ? "Tab: In-Game" : "Tab: Menu Only";
        q_draw_pill_btn(dc, 0, 10, 220, 172, 30,
                        g_q.tabInGame ? (pPref ? C_MINT_HI : C_MINT_BG) : (pPref ? C_CREAM : C_WHITE),
                        g_q.tabInGame ? C_GREEN_DK : C_GRAY_MID, pPref, 1);
        WebUi_DrawTextCenteredShared(q_nftr_set_px, dc, 14, 220 + (pPref ? 2 : 0), 164, 30,
                                     prefLabel, g_q.tabInGame ? QR_GREEN : QR_MUTED);
    }
}

/* ---- Input Handling (Intercepts DS Touch & SELECT Before Scene Update) ---- */

static void handle_open_tap_edit_name(int px, int py) {
    int r, c;
    if (q_hit(px, py, 2, 0, 68, 32)) {
        q_press(300, 0);
        g_q.editNameMode = 0;
        return;
    }
    if (q_hit(px, py, 128, 206, 58, 38)) {
        q_press(301, 0x13);
        if (g_q.editLen > 0) {
            q_copy_str(g_q.playerName, sizeof(g_q.playerName), g_q.editBuf);
            WebLobby_SetPlayerName(g_q.playerName);
            q_enqueue(QUI_ACT_SET_NAME, g_q.playerName);
        }
        g_q.editNameMode = 0;
        return;
    }
    if (q_hit(px, py, 6, 206, 62, 38)) {
        if (g_q.editLen > 0 && g_q.editLen < 10) {
            g_q.editBuf[g_q.editLen++] = ' ';
            g_q.editBuf[g_q.editLen] = '\0';
            q_press(302, 0x13);
        }
        return;
    }
    if (q_hit(px, py, 74, 206, 48, 38)) {
        if (g_q.editLen > 0) {
            g_q.editBuf[--g_q.editLen] = '\0';
            if (g_q.editLen == 0) g_q.editUpper = 1;
            q_press(303, 0);
        }
        return;
    }
    if (!g_q.editDigits) {
        const char *const *rows = g_q.editUpper ? Q_ALPHA_UPPER : Q_ALPHA_LOWER;
        for (r = 0; r < 3; r++) {
            int ky = 38 + r * 41;
            for (c = 0; c < 7; c++) {
                int kx = 6 + c * 26;
                if (q_hit(px, py, kx, ky, 24, 37)) {
                    if (g_q.editLen < 10) {
                        int wasEmpty = (g_q.editLen == 0);
                        g_q.editBuf[g_q.editLen++] = rows[r][c];
                        g_q.editBuf[g_q.editLen] = '\0';
                        if (wasEmpty && g_q.editUpper) g_q.editUpper = 0;
                        q_press(320 + r * 8 + c, 0x13);
                    }
                    return;
                }
            }
        }
        for (c = 0; c < 5; c++) {
            int kx = 6 + c * 21;
            if (q_hit(px, py, kx, 161, 19, 37)) {
                if (g_q.editLen < 10) {
                    int wasEmpty = (g_q.editLen == 0);
                    g_q.editBuf[g_q.editLen++] = rows[3][c];
                    g_q.editBuf[g_q.editLen] = '\0';
                    if (wasEmpty && g_q.editUpper) g_q.editUpper = 0;
                    q_press(320 + 24 + c, 0x13);
                }
                return;
            }
        }
        if (q_hit(px, py, 113, 161, 36, 37)) {
            g_q.editUpper ^= 1;
            q_press(304, 0x13);
            return;
        }
        if (q_hit(px, py, 151, 161, 35, 37)) {
            g_q.editDigits = 1;
            q_press(305, 0x13);
            return;
        }
    } else {
        for (r = 0; r < 3; r++) {
            int ky = 38 + r * 41;
            for (c = 0; c < 5; c++) {
                int kx = 7 + c * 36;
                if (q_hit(px, py, kx, ky, 34, 37)) {
                    if (g_q.editLen < 10) {
                        g_q.editBuf[g_q.editLen++] = Q_DIGIT_ROWS[r][c];
                        g_q.editBuf[g_q.editLen] = '\0';
                        q_press(350 + r * 6 + c, 0x13);
                    }
                    return;
                }
            }
        }
        if (q_hit(px, py, 7, 161, 86, 37)) {
            g_q.editDigits = 0;
            q_press(305, 0x13);
            return;
        }
        if (q_hit(px, py, 97, 161, 88, 37)) {
            g_q.editUpper ^= 1;
            q_press(304, 0x13);
            return;
        }
    }
}

static void handle_open_tap(int px, int py) {
    if (g_q.editNameMode) {
        handle_open_tap_edit_name(px, py);
        return;
    }

    /* Header: Close (left) + Name (right) */
    if (q_hit(px, py, 2, 0, 60, 32)) {
        q_press(100, 0);
        g_q.open = 0;
        return;
    }
    if (q_hit(px, py, 62, 0, 128, 32)) {
        q_press(101, 0x13);
        q_copy_str(g_q.editBuf, sizeof(g_q.editBuf), g_q.playerName);
        g_q.editLen = (int)strlen(g_q.editBuf);
        g_q.editDigits = 0;
        g_q.editUpper = (g_q.editLen == 0) ? 1 : 0;
        g_q.editNameMode = 1;
        return;
    }

    if (g_q.phase == QUI_PHASE_MATCH_FOUND) {
        if (q_hit(px, py, 12, 110, 168, 48)) {
            q_press(200, 0x13);
            g_q.open = 0;
            q_enqueue(QUI_ACT_ACCEPT_MATCH, "");
            return;
        }
        if (q_hit(px, py, 12, 172, 168, 40)) {
            q_press(201, 0);
            g_q.open = 0;
            q_enqueue(QUI_ACT_DECLINE_MATCH, "");
            return;
        }
        return;
    }

    if (g_q.phase == QUI_PHASE_MISSED) {
        if (q_hit(px, py, 12, 114, 168, 44)) {
            q_press(210, 0x13);
            q_enqueue(QUI_ACT_QUEUE_BG, mode_from_count(g_q.questionCount));
            return;
        }
        if (q_hit(px, py, 12, 172, 168, 40)) {
            q_press(211, 0);
            g_q.phase = QUI_PHASE_IDLE;
            q_enqueue(QUI_ACT_CLEAR_MISSED, "");
            return;
        }
        return;
    }

    if (g_q.phase == QUI_PHASE_QUEUED || g_q.phase == QUI_PHASE_CONNECTING) {
        if (q_hit(px, py, 14, 102, 164, 40)) {
            q_press(220, 0x13);
            g_q.open = 0;
            q_enqueue(QUI_ACT_OPEN_LOBBY, "");
            return;
        }
        if (q_hit(px, py, 14, 152, 164, 38)) {
            q_press(221, 0x13);
            g_q.open = 0;
            return;
        }
        if (q_hit(px, py, 14, 200, 164, 38)) {
            q_press(222, 0);
            q_enqueue(QUI_ACT_LEAVE_QUEUE, "");
            return;
        }
        return;
    }

    /* IDLE / ERROR */
    {
        static const char *const kModes[3] = { "calc30", "calc50", "calc100" };
        static const int kCounts[3] = { 30, 50, 100 };
        int i;
        for (i = 0; i < 3; i++) {
            int y = 50 + i * 44;
            if (q_hit(px, py, 10, y, 172, 36)) {
                q_press(110 + i, 0x13);
                g_q.questionCount = kCounts[i];
                g_q.phase = QUI_PHASE_CONNECTING;
                g_q.open = 0;
                q_enqueue(QUI_ACT_QUEUE_BG, kModes[i]);
                return;
            }
        }
    }
    if (q_hit(px, py, 10, 182, 82, 30)) {
        q_press(120, 0x13);
        g_q.open = 0;
        q_enqueue(QUI_ACT_CREATE_PRIV, mode_from_count(g_q.questionCount));
        return;
    }
    if (q_hit(px, py, 100, 182, 82, 30)) {
        q_press(121, 0x13);
        g_q.open = 0;
        q_enqueue(QUI_ACT_JOIN_CODE, mode_from_count(g_q.questionCount));
        return;
    }
    if (q_hit(px, py, 10, 220, 172, 30)) {
        g_q.tabInGame = g_q.tabInGame ? 0 : 1;
        q_press(122, 0x13);
        q_enqueue(QUI_ACT_SET_TAB_PREF, g_q.tabInGame ? "1" : "0");
        return;
    }
}

/* ---- Smooth Slide-Phase State Machine (Title Button <-> Right-Edge Tab) ---- */

static void step_slide_animation(int anchor) {
    int target;
    if (anchor == ANCHOR_HIDDEN) {
        g_q.wasTitleReady = 0;
        g_q.titleIdleFrames = 0;
        g_q.slidePhase = 0;
        return;
    }
    if (anchor == ANCHOR_TITLE_HEADER) {
        if (g_FadeMode == 0) {
            if (g_q.titleIdleFrames < 4) {
                g_q.titleIdleFrames++;
            }
            if (g_q.titleIdleFrames >= 3) {
                g_q.wasTitleReady = 1;
            }
        } else if (g_FadeDirection != 0) {
            /* Fading IN to Title (e.g., startup from Caution/Logos): NEVER slide out! */
            g_q.titleIdleFrames = 0;
        }
        /* Only slide smoothly right into the persistent Q tab when fading OUT of Title
         * (g_FadeDirection == 0) after Title has settled into its interactive idle state. */
        if (g_q.tabInGame && g_q.wasTitleReady && g_FadeMode != 0 && g_FadeDirection == 0 &&
            g_AppMode != APP_MODE_WIRELESS && g_PlayMode != PLAY_MODE_VS_CALC) {
            target = Q_SLIDE_MAX;
        } else {
            target = 0;
        }
    } else {
        /* ANCHOR_RIGHT_TAB: finish sliding smoothly into the right-edge tab */
        g_q.wasTitleReady = 0;
        g_q.titleIdleFrames = 0;
        target = Q_SLIDE_MAX;
    }

    if (g_q.slidePhase < target) {
        g_q.slidePhase++;
    } else if (g_q.slidePhase > target) {
        g_q.slidePhase--;
    }
}

/* ---- Public Lifecycle & Frame Hooks ---- */

void GameQueueUi_Reset(void) {
    int prevPref = g_q.tabInGame ? 1 : 0;
    int prevTabY = g_q.tabY;
    int hadInit = (g_q.playerName[0] != '\0');
    memset(&g_q, 0, sizeof(g_q));
    g_q.tabInGame = hadInit ? prevPref : 1; /* Default ON: slide into persistent right-edge tab */
    g_q.tabY = hadInit ? clamp_tab_y(prevTabY) : Q_TITLE_Y;
    g_q.questionCount = 30;
    g_q.rttMs = -1;
    q_copy_str(g_q.playerName, sizeof(g_q.playerName), "Player");
    WebUi_SharedFontReset();
}

int GameQueueUi_HandleInput(uint16_t *touchX, uint16_t *touchY, uint16_t *touchDown,
                            uint8_t *touchTriggered, uint16_t *padTriggered) {
    int anchor = compute_anchor_kind();
    int rawDown = (touchDown != 0 && *touchDown != 0) ? 1 : 0;
    int tapped = (rawDown && !g_q.prevRawDown) ? 1 : 0;
    int px = (touchY != 0) ? (int)(*touchY) : 0;
    int py = (touchX != 0) ? (255 - (int)(*touchX)) : 0;
    uint16_t pad = (padTriggered != 0) ? *padTriggered : 0u;

    g_q.prevRawDown = rawDown;
    if (!rawDown) {
        g_q.swallowUntilRelease = 0;
    }

    g_q.animTick++;
    if (g_q.pressTimer > 0) {
        g_q.pressTimer--;
        if (g_q.pressTimer == 0) g_q.pressId = -1;
    }

    step_slide_animation(anchor);

    /* Never keep overlay or tab drag active on forbidden scenes */
    if (is_always_forbidden_scene()) {
        g_q.open = 0;
        g_q.editNameMode = 0;
        g_q.tabTouchActive = 0;
        g_q.tabDragging = 0;
        if (g_q.swallowUntilRelease) {
            if (touchDown) *touchDown = 0;
            if (touchTriggered) *touchTriggered = 0;
        }
        return 0;
    }

    /* Match Found alert: ALWAYS alert even if tabInGame==0 and player queued from Title */
    if (g_q.phase == QUI_PHASE_MATCH_FOUND &&
        g_q.matchFoundSeq != g_q.seenMatchFoundSeq) {
        g_q.seenMatchFoundSeq = g_q.matchFoundSeq;
        Audio_PlaySfx(0x27);
        if (!is_active_minigame_scene(g_CurSceneId) && g_FadeMode == 0 && !rawDown) {
            g_q.open = 1;
            g_q.editNameMode = 0;
        }
    }

    if (anchor == ANCHOR_HIDDEN && !g_q.open) {
        g_q.editNameMode = 0;
        g_q.tabTouchActive = 0;
        g_q.tabDragging = 0;
        if (g_q.swallowUntilRelease) {
            if (touchDown) *touchDown = 0;
            if (touchTriggered) *touchTriggered = 0;
        }
        return 0;
    }

    /* DS hardware SELECT button (bit 2 = 0x0004) toggles overlay cleanly when available */
    if ((pad & 0x0004u) != 0 && g_FadeMode == 0 && anchor != ANCHOR_HIDDEN) {
        *padTriggered &= (uint16_t)~0x0004u;
        g_q.tabTouchActive = 0;
        g_q.tabDragging = 0;
        if (g_q.open) {
            g_q.open = 0;
            g_q.editNameMode = 0;
            Audio_PlaySfx(0);
        } else {
            g_q.open = 1;
            g_q.editNameMode = 0;
            Audio_PlaySfx(0x13);
            q_enqueue(QUI_ACT_REFRESH_POLL, "");
        }
        if (rawDown) g_q.swallowUntilRelease = 1;
        if (touchDown) *touchDown = 0;
        if (touchTriggered) *touchTriggered = 0;
        return g_q.open;
    }

    if (g_q.open) {
        g_q.tabTouchActive = 0;
        g_q.tabDragging = 0;
        if (tapped) {
            handle_open_tap(px, py);
            if (!g_q.open) {
                g_q.swallowUntilRelease = 1;
            }
        } else if ((pad & 0x0002u) != 0) { /* B button */
            Audio_PlaySfx(0);
            if (g_q.editNameMode) {
                g_q.editNameMode = 0;
            } else {
                g_q.open = 0;
            }
        }
        if (touchDown) *touchDown = 0;
        if (touchTriggered) *touchTriggered = 0;
        if (padTriggered) *padTriggered = 0;
        return 1;
    }

    /* Active press / vertical drag on the persistent right-edge tab (Android bubble-style vertical drag) */
    if (g_q.tabTouchActive) {
        if (anchor != ANCHOR_RIGHT_TAB) {
            g_q.tabTouchActive = 0;
            g_q.tabDragging = 0;
            g_q.pressId = -1;
            g_q.pressTimer = 0;
        } else if (rawDown) {
            int dy = py - g_q.tabTouchStartY;
            if (!g_q.tabDragging && (dy >= Q_DRAG_THRESH || dy <= -Q_DRAG_THRESH)) {
                g_q.tabDragging = 1;
                g_q.pressId = -1;
                g_q.pressTimer = 0;
            }
            if (g_q.tabDragging) {
                g_q.tabY = clamp_tab_y(g_q.tabDragStartTabY + dy);
            }
            if (touchDown) *touchDown = 0;
            if (touchTriggered) *touchTriggered = 0;
            return 0;
        } else {
            /* Finger / stylus lifted */
            int wasDragging = g_q.tabDragging;
            g_q.tabTouchActive = 0;
            g_q.tabDragging = 0;
            g_q.pressId = -1;
            g_q.pressTimer = 0;
            if (!wasDragging) {
                Audio_PlaySfx(0x13);
                g_q.open = 1;
                g_q.editNameMode = 0;
                q_enqueue(QUI_ACT_REFRESH_POLL, "");
                return 1;
            } else {
                char ybuf[12];
                snprintf(ybuf, sizeof(ybuf), "%d", g_q.tabY);
                q_enqueue(QUI_ACT_SET_TAB_Y, ybuf);
                return 0;
            }
        }
    }

    if (g_q.swallowUntilRelease) {
        if (touchDown) *touchDown = 0;
        if (touchTriggered) *touchTriggered = 0;
        return 0;
    }

    /* Closed state: intercept taps inside the active toggle button / right-edge tab */
    if (tapped && g_FadeMode == 0 && anchor != ANCHOR_HIDDEN) {
        int tx, ty, tw, th;
        if (get_toggle_rect_for_anchor(anchor, &tx, &ty, &tw, &th) &&
            q_hit(px, py, tx - 3, ty - 2, tw + 5, th + 4)) {
            if (anchor == ANCHOR_RIGHT_TAB) {
                /* Defer open until lift so vertical drag moves the tab without opening overlay.
                 * Keep pressId clear so the straight-down drop shadow NEVER flickers off on drag! */
                g_q.tabTouchActive = 1;
                g_q.tabDragging = 0;
                g_q.tabTouchStartY = py;
                g_q.tabDragStartTabY = clamp_tab_y(g_q.tabY);
                if (touchDown) *touchDown = 0;
                if (touchTriggered) *touchTriggered = 0;
                return 0;
            }
            q_press(10, 0x13);
            g_q.open = 1;
            g_q.editNameMode = 0;
            g_q.swallowUntilRelease = 1;
            q_enqueue(QUI_ACT_REFRESH_POLL, "");
            if (touchDown) *touchDown = 0;
            if (touchTriggered) *touchTriggered = 0;
            return 1;
        }
    }

    return 0;
}

void GameQueueUi_CompositeFrame(uint8_t *fbMain, uint8_t *fbSub) {
    DrawCtx dc;
    int anchor;
    int mainOnTop;

    if (!fbMain || !fbSub || is_always_forbidden_scene()) return;
    anchor = compute_anchor_kind();
    if (anchor == ANCHOR_HIDDEN && !g_q.open && g_q.phase != QUI_PHASE_MATCH_FOUND) return;

    ensure_palettes();
    memset(&dc, 0, sizeof(dc));
    /* Route through REG_POWCNT1 (bit 15 = Display Swap) so dc.fbSub ALWAYS targets the
     * physical touch screen and dc.fbMain ALWAYS targets the physical display screen,
     * even in scenes like zoomed-in Sudoku that call GX_SetDispSelect(0)! */
    mainOnTop = (NDS_REG16(0x04000304u) & 0x8000u) != 0u;
    dc.fbMain = mainOnTop ? fbMain : fbSub;
    dc.fbSub  = mainOnTop ? fbSub  : fbMain;
    dc.isMain = 0;
    /* Sync Title fade brightness on initial entry & fade-in (or fade-out in Menu-Only mode)
     * so Queue fades seamlessly alongside the native Title buttons with zero 1-frame flash. */
    if (!g_q.open && anchor == ANCHOR_TITLE_HEADER &&
        (!g_q.wasTitleReady || (g_FadeMode != 0 && (g_FadeDirection != 0 || !g_q.tabInGame)))) {
        dc.masterBright = NDS_REG16(mainOnTop ? 0x0400106Cu : 0x0400006Cu);
    }

    if (g_q.open) {
        render_open_main_card(&dc);
        render_open_sub_panel(&dc);
    } else if (anchor != ANCHOR_HIDDEN) {
        render_closed_indicator(&dc, anchor);
    } else if (g_q.phase == QUI_PHASE_MATCH_FOUND && g_CurSceneId != SCENE_WIRELESS_VS_HOST) {
        /* If Title-Only mode is enabled and player queued from Title, still show Match Found strip! */
        render_closed_indicator(&dc, ANCHOR_RIGHT_TAB);
    }
}

/* ---- Transport <-> C Sync & Action Queue ---- */

void GameQueueUi_SyncState(int phase, int questionCount, int playerCount,
                           int elapsedSec, int autoDeclineSec, int autoDeclineTotalSec,
                           int matchFoundSeq, int rttMs,
                           const char *playerName, const char *statusMsg) {
    g_q.phase               = phase;
    g_q.questionCount       = (questionCount == 50 || questionCount == 100) ? questionCount : 30;
    g_q.playerCount         = playerCount;
    g_q.elapsedSec          = elapsedSec;
    g_q.autoDeclineSec      = autoDeclineSec;
    g_q.autoDeclineTotalSec = autoDeclineTotalSec;
    g_q.matchFoundSeq       = matchFoundSeq;
    g_q.rttMs               = rttMs;
    if (playerName && playerName[0] != '\0') {
        q_copy_str(g_q.playerName, sizeof(g_q.playerName), playerName);
    }
    q_copy_str(g_q.statusMsg, sizeof(g_q.statusMsg), statusMsg ? statusMsg : "");
}

void GameQueueUi_SetTabInGame(int enabled) {
    g_q.tabInGame = enabled ? 1 : 0;
    if (!g_q.tabInGame && g_CurSceneId != SCENE_TITLE) {
        g_q.slidePhase = 0;
    }
}

int GameQueueUi_GetTabInGame(void) {
    return g_q.tabInGame ? 1 : 0;
}

void GameQueueUi_SetTabY(int y) {
    g_q.tabY = clamp_tab_y(y);
}

int GameQueueUi_GetTabY(void) {
    return clamp_tab_y(g_q.tabY);
}

int GameQueueUi_PollAction(void) {
    int type;
    if (g_q.qHead == g_q.qTail) {
        g_q.lastPoppedArg[0] = '\0';
        return QUI_ACT_NONE;
    }
    type = g_q.queue[g_q.qHead].type;
    q_copy_str(g_q.lastPoppedArg, sizeof(g_q.lastPoppedArg), g_q.queue[g_q.qHead].arg);
    g_q.qHead = (g_q.qHead + 1) % Q_ACT_CAP;
    return type;
}

const char *GameQueueUi_GetActionArg(void) {
    return g_q.lastPoppedArg;
}

int GameQueueUi_IsOpen(void) {
    return g_q.open ? 1 : 0;
}

void GameQueueUi_SetOpen(int open) {
    if (compute_anchor_kind() == ANCHOR_HIDDEN && !open) {
        g_q.open = 0;
        g_q.editNameMode = 0;
        return;
    }
    g_q.open = open ? 1 : 0;
    if (!g_q.open) g_q.editNameMode = 0;
}

int GameQueueUi_WantsKeyboard(void) {
    return (g_q.open && g_q.editNameMode) ? 1 : 0;
}

void GameQueueUi_KeyInput(int keyCode) {
    if (!GameQueueUi_WantsKeyboard()) return;
    if (keyCode == 27) {
        Audio_PlaySfx(0);
        g_q.editNameMode = 0;
        return;
    }
    if (keyCode == 8) {
        if (g_q.editLen > 0) {
            g_q.editBuf[--g_q.editLen] = '\0';
            Audio_PlaySfx(0);
        }
    } else if (keyCode == 13) {
        Audio_PlaySfx(0x13);
        if (g_q.editLen > 0) {
            q_copy_str(g_q.playerName, sizeof(g_q.playerName), g_q.editBuf);
            WebLobby_SetPlayerName(g_q.playerName);
            q_enqueue(QUI_ACT_SET_NAME, g_q.playerName);
        }
        g_q.editNameMode = 0;
    } else if (keyCode >= 0x20 && keyCode <= 0x7E) {
        if (g_q.editLen < 10 && !(keyCode == ' ' && g_q.editLen == 0)) {
            g_q.editBuf[g_q.editLen++] = (char)keyCode;
            g_q.editBuf[g_q.editLen] = '\0';
            Audio_PlaySfx(0x13);
        }
    }
}

int GameQueueUi_GetAnchorKind(void) {
    return compute_anchor_kind();
}

int GameQueueUi_GetSlidePhase(void) {
    return g_q.slidePhase;
}

int GameQueueUi_GetToggleRect(int *outX, int *outY, int *outW, int *outH) {
    int x = 0, y = 0, w = 0, h = 0;
    int anchor = compute_anchor_kind();
    int ok = get_toggle_rect_for_anchor(anchor, &x, &y, &w, &h);
    if (outX) *outX = x;
    if (outY) *outY = y;
    if (outW) *outW = w;
    if (outH) *outH = h;
    return ok;
}
