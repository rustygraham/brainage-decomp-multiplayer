/* 100% Game-Native DS Online Lobby for Brain Age Multiplayer (V2-M3.5).
 *
 * Runs inside SCENE_WIRELESS_VS_HOST (0x09) with four crisp DS-native views:
 *   0. LOBBY_SUB_MODE_SELECT  : Kawashima 3D + speech bubble (Main) |
 *                               Back, Name pill, Public Match, Create Room, Join Code (Sub)
 *   1. LOBBY_SUB_ENTER_CODE   : 4-char code display (Main) | 31-char + <- keypad, Clear, Join (Sub)
 *   2. LOBBY_SUB_EDIT_NAME    : 10-char nickname display (Main) | QWERTY+digits keypad, Space/Del/OK (Sub)
 *   3. LOBBY_SUB_WAITING_ROOM : Live 16P 2x8 roster + countdown (Main) |
 *                               Leave, N/16 + signal, Ready toggle, Start Match, Copy Link (Sub)
 *
 * Uses exact NFTR glyph measurement, optical centering, and pixel-accurate
 * truncation from web_ui.c on the user's loaded general_eu_14.NFTR font.
 */

#include "web_lobby.h"
#include "web_net.h"
#include "web_ui.h"
#include "menu_patch.h"
#include "nds_mmio.h"
#include "game/scene_ids.h"
#include "game/wireless.h"
#include <stdio.h>
#include <string.h>

/* ---- Game Engine Globals & Helpers ---- */

extern int32_t  g_AppMode;
extern int32_t  g_PlayMode;
extern int32_t  g_CurSceneId;
extern int32_t  g_NextSceneId;
extern uint8_t  g_IsLeftHanded;
extern int32_t  g_FadeMode;
extern int32_t  g_FadeNextMode;
extern int32_t  g_FadeTimer;
extern uint16_t g_PadTriggered;
extern void     hle_input_get_touch(int *down, int *x, int *y);

extern void  SceneMgr_ChangeScene(int32_t scene);
extern void *AppHeap_AllocObj(uint32_t sz);
extern void  AppHeap_FreeObj(void *p);
extern void *Audio_PlaySfx(int32_t sfx);
extern void  DocDialog_SetImmediateMsg(void *dialog, const char *msg);
extern void *TextMgr_Create(void *m, int32_t a1, int32_t a2, int32_t a3,
                            int32_t b1, int32_t b2, int32_t b3,
                            int32_t c1, int32_t c2, const char *path);
extern void *TextMgr_Destroy(void *m);

/* ---- Non-Overlapping VRAM Layout Constants ---- */
#define LOBBY_MAIN_BG1_CHR_OFF  0x04000u
#define LOBBY_MAIN_BG1_SCR_OFF  0x00000u
#define LOBBY_MAIN_BG0_CHR_OFF  0x20000u
#define LOBBY_MAIN_BG0_SCR_OFF  0x00800u

#define LOBBY_SUB_BG3_CHR_OFF   0x0C000u
#define LOBBY_SUB_BG3_SCR_OFF   0x02000u
#define LOBBY_SUB_BG2_CHR_OFF   0x14000u
#define LOBBY_SUB_BG2_SCR_OFF   0x02800u

/* Backdrop 4bpp palette indices (Main Pal 14 & Sub Pal 14) */
#define COL_TRANS       0
#define COL_WHITE       1
#define COL_MINT_HDR    2  /* exact native header belt mint (189,255,230) */
#define COL_MINT_BG     3  /* soft card mint fill */
#define COL_MINT_HI     4  /* ready / active highlight mint */
#define COL_GREEN_BTN   5  /* primary emerald Start Match / Join fill */
#define COL_GREEN_DARK  6  /* forest green border */
#define COL_RED_BTN     7  /* native End/Back/Leave crimson fill */
#define COL_RED_DARK    8  /* crimson border */
#define COL_GRAY_LT     9  /* subtle empty slot / disabled button fill */
#define COL_GRAY_MID   10  /* crisp card hairline border */
#define COL_GRAY_DARK  11  /* soft drop shadow */
#define COL_CREAM      12  /* warm press highlight / error bg */
#define COL_BLUE_ACC   13  /* player stripe blue */
#define COL_ORANGE_ACC 14  /* player stripe orange */
#define COL_PURPLE_ACC 15  /* player stripe purple */

/* 5-color anti-aliased NFTR text ramps in Pal 15 (Main & Sub) */
static const uint8_t TXT_DARK[4]  = { 1, 1, 2, 3 };
static const uint8_t TXT_GREEN[4] = { 4, 4, 5, 6 };
static const uint8_t TXT_WHITE[4] = { 7, 7, 8, 9 };
static const uint8_t TXT_MUTED[4] = { 10, 10, 11, 12 };
static const uint8_t TXT_RED[4]   = { 13, 13, 14, 15 };

/* Unambiguous 31-character room-code alphabet (matches server/src/protocol.js 1:1,
 * excluding 0/O/1/I/L). Cell 31 (bottom-right of 4x8 grid) is the <- Backspace key. */
static const char CODE_KEYS[32] = "23456789ABCDEFGHJKMNPQRSTUVWXYZ";
#define CODE_KEY_COUNT 31

/* Spacious name keypad pages (7-col ABC with a/A & 123 toggles; 5-col 123/symbols page) */
static const char *const NAME_ALPHA_UPPER[4] = {
    "ABCDEFG",
    "HIJKLMN",
    "OPQRSTU",
    "VWXYZ",
};
static const char *const NAME_ALPHA_LOWER[4] = {
    "abcdefg",
    "hijklmn",
    "opqrstu",
    "vwxyz",
};
static const char *const NAME_DIGIT_ROWS[3] = {
    "12345",
    "67890",
    "-_.!?",
};

/* ---- Action Queue & Lobby State ---- */

#define ACT_QUEUE_CAP 8

typedef struct LobbyAction {
    int  type;
    char arg[24];
} LobbyAction;

typedef struct WebLobbyState {
    int      active;
    void    *textMgr;
    int      subState;
    int      mainIsCard;
    int      dirty;
    int      headerDirty;
    char     lastHeader[24];

    /* Saved DocDialog Main display regs */
    uint32_t savedDispcnt;
    uint16_t savedBg0Cnt;
    uint16_t savedBg1Cnt;
    uint16_t savedBg3Cnt;
    uint32_t savedBg0Ofs;
    uint32_t savedBg1Ofs;
    uint8_t  lastLeftHanded;

    /* Touch edge detection + press highlight */
    int      prevTouchDown;
    int      pressId;
    int      pressTimer;
    int      copiedTimer;

    /* Input buffers */
    char     playerName[16];
    char     editNameBuf[16];
    int      editNameLen;
    int      editUpper;
    int      editDigits;
    char     codeBuf[8];
    int      codeLen;

    /* Synced network state from web/net.js */
    int      netPhase;
    char     roomCode[16];
    int      isPrivate;
    int      isHost;
    int      myAid;
    int      playerCount;
    int      countdownSec;
    int      rttMs;
    int      localReady;
    char     statusMsg[128];
    char     bubbleMsg[192];
    int      bubbleDirty;

    /* Pending deep-link / play-again / anywhere-queue boot flags */
    int      pendingPlayAgainReturn;
    int      pendingOpenAction; /* 0=none, 1=create private, 2=enter code */
    char     pendingInviteCode[8];

    /* Outbound WASM -> JS ring buffer */
    LobbyAction queue[ACT_QUEUE_CAP];
    int      qHead;
    int      qTail;
    char     lastPoppedArg[24];
} WebLobbyState;

static WebLobbyState g_lb;

/* ---- Utility Helpers ---- */

static inline uint16_t rgb555(int r, int g, int b) {
    return (uint16_t)(((r >> 3) & 31) | (((g >> 3) & 31) << 5) | (((b >> 3) & 31) << 10));
}

static void copy_str_safe(char *dst, size_t cap, const char *src) {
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

static void enqueue_action(int type, const char *arg) {
    int nextTail = (g_lb.qTail + 1) % ACT_QUEUE_CAP;
    if (nextTail == g_lb.qHead) {
        g_lb.qHead = (g_lb.qHead + 1) % ACT_QUEUE_CAP;
    }
    g_lb.queue[g_lb.qTail].type = type;
    copy_str_safe(g_lb.queue[g_lb.qTail].arg, sizeof(g_lb.queue[g_lb.qTail].arg), arg ? arg : "");
    g_lb.qTail = nextTail;
}

static int is_valid_code_char(int ch) {
    int i;
    if (ch >= 'a' && ch <= 'z') ch -= 32;
    for (i = 0; i < CODE_KEY_COUNT; i++) {
        if (CODE_KEYS[i] == (char)ch) return ch;
    }
    return 0;
}

static void set_bubble_message(const char *msg) {
    if (!msg) return;
    if (strncmp(g_lb.bubbleMsg, msg, sizeof(g_lb.bubbleMsg) - 1) != 0) {
        copy_str_safe(g_lb.bubbleMsg, sizeof(g_lb.bubbleMsg), msg);
        g_lb.bubbleDirty = 1;
    }
}

/* ---- 4bpp Portrait Pixel Helpers ---- */

static void write_4bpp_portrait(uint8_t *chr, int px, int py, uint8_t c) {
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

static void canvas_set_px(int is_main, int px, int py, uint8_t c) {
    uint8_t *chr = is_main
        ? &g_nds_vram[NDS_VRAM_MAIN_BG_OFF + LOBBY_MAIN_BG1_CHR_OFF]
        : &g_nds_vram[NDS_VRAM_SUB_BG_OFF  + LOBBY_SUB_BG3_CHR_OFF];
    write_4bpp_portrait(chr, px, py, c);
}

static void text_layer_set_px(void *ctx, int px, int py, uint8_t c) {
    int is_main = (ctx != 0) ? 1 : 0;
    uint8_t *chr = is_main
        ? &g_nds_vram[NDS_VRAM_MAIN_BG_OFF + LOBBY_MAIN_BG0_CHR_OFF]
        : &g_nds_vram[NDS_VRAM_SUB_BG_OFF  + LOBBY_SUB_BG2_CHR_OFF];
    write_4bpp_portrait(chr, px, py, c);
}

static void canvas_fill_rect(int is_main, int x, int y, int w, int h, uint8_t c) {
    int ix, iy;
    for (iy = y; iy < y + h; iy++) {
        for (ix = x; ix < x + w; ix++) {
            canvas_set_px(is_main, ix, iy, c);
        }
    }
}

static void canvas_fill_pill_shape(int is_main, int x, int y, int w, int h, uint8_t col) {
    /* Official Brain Age 5px-radius rounded pill silhouette matching Com_HomeR_US */
    canvas_fill_rect(is_main, x + 5, y,     w - 10, h,      col);
    canvas_fill_rect(is_main, x + 3, y + 1, w - 6,  h - 2,  col);
    canvas_fill_rect(is_main, x + 2, y + 2, w - 4,  h - 4,  col);
    canvas_fill_rect(is_main, x + 1, y + 3, w - 2,  h - 6,  col);
    canvas_fill_rect(is_main, x,     y + 5, w,      h - 10, col);
}

static void canvas_fill_pill_inset(int is_main, int x, int y, int w, int h, uint8_t col) {
    /* Crisp 2px-inset interior face inside a 5px-radius Brain Age pill border */
    canvas_fill_rect(is_main, x + 5, y + 2, w - 10, h - 4,  col);
    canvas_fill_rect(is_main, x + 4, y + 3, w - 8,  h - 6,  col);
    canvas_fill_rect(is_main, x + 3, y + 4, w - 6,  h - 8,  col);
    canvas_fill_rect(is_main, x + 2, y + 5, w - 4,  h - 10, col);
}

/* Authentic Brain Age header button:
 * crisp sharp rectangle, 1px dark colored outer border, 1px crisp white inner outline,
 * vibrant fill, and straight-down (dx=0, dy=+2px) soft cool-grey shadow — ZERO right-edge shadow! */
static void canvas_draw_header_btn(int is_main, int x, int y, int w, int h,
                                   uint8_t fill, uint8_t border, uint8_t inner_hi, int pressed) {
    int by = pressed ? (y + 1) : y;
    if (!pressed) {
        canvas_fill_rect(is_main, x, y + h, w, 2, COL_GRAY_DARK);
    }
    canvas_fill_rect(is_main, x, by, w, h, border);
    if (inner_hi) {
        canvas_fill_rect(is_main, x + 1, by + 1, w - 2, h - 2, inner_hi);
        canvas_fill_rect(is_main, x + 2, by + 2, w - 4, h - 4, fill);
    } else {
        canvas_fill_rect(is_main, x + 1, by + 1, w - 2, h - 2, fill);
    }
}

/* Authentic Brain Age rounded pill button (matches Left / Right / x30 / Public Match):
 * 5px rounded silhouette, straight-down (dx=0, dy=+3px) soft #BDBDBD drop shadow,
 * 2px crisp border, zero right-edge shadow! Press shifts down by +2px into shadow. */
static void canvas_draw_pill_btn(int is_main, int x, int y, int w, int h,
                                 uint8_t fill, uint8_t border, int pressed, int shadow) {
    int by = pressed ? (y + 2) : y;
    if (shadow && !pressed) {
        canvas_fill_pill_shape(is_main, x, y + 3, w, h, COL_GRAY_MID);
    }
    canvas_fill_pill_shape(is_main, x, by, w, h, border);
    canvas_fill_pill_inset(is_main, x, by, w, h, fill);
}

/* Clean flat/soft-rounded box for compact keypad keys, roster slots, & info panels */
static void canvas_draw_box(int is_main, int x, int y, int w, int h,
                            uint8_t fill, uint8_t border, uint8_t inner_hi, int shadow) {
    if (shadow) {
        /* Straight-down soft grey shadow (dx=0, dy=+2px) matching Brain Age style */
        canvas_fill_rect(is_main, x + 2, y + h,     w - 4, 2, COL_GRAY_MID);
        canvas_fill_rect(is_main, x + 1, y + h - 1, w - 2, 2, COL_GRAY_MID);
    }
    /* Crisp 2px rounded corners */
    canvas_fill_rect(is_main, x + 2, y, w - 4, h, border);
    canvas_fill_rect(is_main, x + 1, y + 1, w - 2, h - 2, border);
    canvas_fill_rect(is_main, x, y + 2, w, h - 4, border);
    if (inner_hi) {
        canvas_fill_rect(is_main, x + 2, y + 2, w - 4, h - 4, inner_hi);
        canvas_fill_rect(is_main, x + 3, y + 3, w - 6, h - 6, fill);
    } else {
        canvas_fill_rect(is_main, x + 2, y + 2, w - 4, h - 4, fill);
    }
}

static void canvas_draw_twotone_pill_card(int is_main, int x, int y, int w, int h, int topH,
                                          uint8_t topFill, uint8_t botFill, uint8_t border, int pressed) {
    int by = pressed ? (y + 2) : y;
    /* Official straight-down rounded-pill drop shadow (dx=0, dy=+4px, uniform neutral light grey) */
    if (!pressed) {
        canvas_fill_pill_shape(is_main, x, y + 4, w, h, COL_GRAY_MID);
    }
    /* Crisp 2px rounded outer border */
    canvas_fill_pill_shape(is_main, x, by, w, h, border);
    /* Crisp 2px-inset inner bottom white face */
    canvas_fill_pill_inset(is_main, x, by, w, h, botFill);
    /* Top emerald header band cleanly masked inside the 5px rounded upper corners */
    canvas_fill_rect(is_main, x + 5, by + 2, w - 10, 1,        topFill);
    canvas_fill_rect(is_main, x + 4, by + 3, w - 8,  1,        topFill);
    canvas_fill_rect(is_main, x + 3, by + 4, w - 6,  1,        topFill);
    canvas_fill_rect(is_main, x + 2, by + 5, w - 4,  topH - 3, topFill);
}

/* Draw clean solid mint Sub header bar covering any Sub BG0 baked button slot outlines */
static void draw_clean_sub_header_bar(void) {
    canvas_fill_rect(0, 0, 0, 192, 31, COL_MINT_HDR);
    canvas_fill_rect(0, 0, 31, 192, 1, COL_MINT_HI);
}

/* Draw crisp pixel checkmark inside [x..x+10, y..y+10] */
static void draw_checkmark(int is_main, int x, int y, uint8_t col) {
    canvas_fill_rect(is_main, x + 0, y + 5, 2, 3, col);
    canvas_fill_rect(is_main, x + 2, y + 7, 2, 2, col);
    canvas_fill_rect(is_main, x + 4, y + 5, 2, 3, col);
    canvas_fill_rect(is_main, x + 6, y + 3, 2, 3, col);
    canvas_fill_rect(is_main, x + 8, y + 1, 2, 3, col);
}

/* Draw crisp pixel backspace arrow (<-) centered inside keypad cell */
static void draw_backspace_arrow(int is_main, int bx, int by, int bw, int bh, uint8_t col) {
    int cx = bx + bw / 2;
    int cy = by + bh / 2;
    /* Arrowhead pointing left */
    canvas_fill_rect(is_main, cx - 5, cy - 1, 2, 2, col);
    canvas_fill_rect(is_main, cx - 3, cy - 3, 2, 6, col);
    canvas_fill_rect(is_main, cx - 1, cy - 4, 2, 2, col);
    canvas_fill_rect(is_main, cx - 1, cy + 2, 2, 2, col);
    /* Horizontal shaft */
    canvas_fill_rect(is_main, cx - 3, cy - 1, 9, 2, col);
}

static void init_backdrop_palette(uint16_t *pal14) {
    pal14[COL_TRANS]      = 0x0000;
    pal14[COL_WHITE]      = rgb555(255, 255, 255);
    pal14[COL_MINT_HDR]   = rgb555(189, 255, 230);
    pal14[COL_MINT_BG]    = rgb555(232, 252, 242);
    pal14[COL_MINT_HI]    = rgb555(196, 244, 218);
    pal14[COL_GREEN_BTN]  = rgb555(16, 162, 78);
    pal14[COL_GREEN_DARK] = rgb555(12, 118, 56);
    pal14[COL_RED_BTN]    = rgb555(236, 20, 74);
    pal14[COL_RED_DARK]   = rgb555(168, 12, 50);
    pal14[COL_GRAY_LT]    = rgb555(238, 242, 240);
    pal14[COL_GRAY_MID]   = rgb555(189, 189, 189); /* exact official straight-down button shadow grey */
    pal14[COL_GRAY_DARK]  = rgb555(150, 162, 156);
    pal14[COL_CREAM]      = rgb555(255, 242, 206);
    pal14[COL_BLUE_ACC]   = rgb555(42, 118, 236);
    pal14[COL_ORANGE_ACC] = rgb555(236, 132, 28);
    pal14[COL_PURPLE_ACC] = rgb555(152, 68, 212);
}

static int active_question_count(void) {
    if (g_VsQuestionCount == 50) return 50;
    if (g_VsQuestionCount == 100) return 100;
    return 30;
}

static const char *active_mode_str(void) {
    if (g_VsQuestionCount == 50) return "calc50";
    if (g_VsQuestionCount == 100) return "calc100";
    return "calc30";
}

static void init_main_backdrop_palette(uint16_t *pal14) {
    /* Main BG1 palette: reuses Sub-only button slots (2, 6, 8) for 8 distinct player stripe hues:
     * Blue(13), Coral(7), Orange(14), Gold(8), Emerald(5), Teal(2), Violet(15), Magenta(6). */
    init_backdrop_palette(pal14);
    pal14[2]  = rgb555(14, 168, 184);  /* vivid teal stripe */
    pal14[6]  = rgb555(212, 52, 160);  /* bright magenta stripe */
    pal14[8]  = rgb555(224, 172, 16);  /* rich gold stripe */
    pal14[13] = rgb555(36, 114, 236);  /* royal blue stripe */
    pal14[14] = rgb555(240, 128, 22);  /* warm orange stripe */
    pal14[15] = rgb555(138, 68, 220);  /* vivid violet stripe */
}

static uint8_t slot_stripe_pal(int slotIdx) {
    /* 8 distinct vibrant hues across column 1 (0..7) and offset across column 2 (8..15)
     * so adjacent vertical and horizontal player cards never share identical stripes. */
    static const uint8_t hues[8] = {
        COL_BLUE_ACC,   /* Blue */
        COL_RED_BTN,    /* Coral / Red */
        COL_ORANGE_ACC, /* Orange */
        COL_RED_DARK,   /* Gold (main_pal14[8]) */
        COL_GREEN_BTN,  /* Emerald */
        COL_MINT_HDR,   /* Teal (main_pal14[2]) */
        COL_PURPLE_ACC, /* Violet */
        COL_GREEN_DARK, /* Magenta (main_pal14[6]) */
    };
    int idx = (slotIdx < 8) ? (slotIdx & 7) : ((slotIdx + 3) & 7);
    return hues[idx];
}

static void init_text_palette(uint16_t *pal15) {
    pal15[0]  = 0x0000;
    /* TXT_DARK: crisp charcoal */
    pal15[1]  = rgb555(152, 164, 158);
    pal15[2]  = rgb555(84, 94, 88);
    pal15[3]  = rgb555(28, 34, 30);
    /* TXT_GREEN: rich forest / emerald green */
    pal15[4]  = rgb555(126, 200, 156);
    pal15[5]  = rgb555(48, 154, 92);
    pal15[6]  = rgb555(12, 116, 56);
    /* TXT_WHITE: crisp white on emerald/crimson buttons */
    pal15[7]  = rgb555(212, 236, 224);
    pal15[8]  = rgb555(240, 250, 245);
    pal15[9]  = rgb555(255, 255, 255);
    /* TXT_MUTED: smooth dark grey for subtitles & disabled states */
    pal15[10] = rgb555(164, 176, 170);
    pal15[11] = rgb555(122, 136, 128);
    pal15[12] = rgb555(82, 98, 90);
    /* TXT_RED: vibrant crimson for alerts/countdown */
    pal15[13] = rgb555(240, 164, 172);
    pal15[14] = rgb555(232, 84, 96);
    pal15[15] = rgb555(216, 24, 42);
}

/* ---- Main Screen Mode Switching (DocDialog 3D vs Full Card) ---- */

static void apply_main_mode(int wantCard) {
    if (wantCard == g_lb.mainIsCard) {
        if (wantCard) {
            NDS_REG32(0x04000010u) = 0u; /* Main BG0 HOFS/VOFS = 0 (32x24 1:1 map) */
            NDS_REG32(0x04000014u) = 0u; /* Main BG1 HOFS/VOFS = 0 (32x24 1:1 map) */
        }
        return;
    }
    g_lb.mainIsCard = wantCard;
    if (wantCard) {
        NDS_REG32(0x04000000u) = (g_lb.savedDispcnt & ~0x1F08u) | 0x0700u;
        NDS_REG16(0x04000008u) = (uint16_t)((8u << 2) | (1u << 8) | 0u);  /* Main BG0: Text prio 0 */
        NDS_REG16(0x0400000Au) = (uint16_t)((1u << 2) | (0u << 8) | 1u);  /* Main BG1: Card prio 1 */
        NDS_REG16(0x0400000Cu) = (uint16_t)((NDS_REG16(0x0400000Cu) & ~3u) | 2u);
        NDS_REG32(0x04000010u) = 0u; /* Zero scroll offsets (Left-Handed native sets VOFS=64) */
        NDS_REG32(0x04000014u) = 0u;
    } else {
        NDS_REG32(0x04000000u) = g_lb.savedDispcnt;
        NDS_REG16(0x04000008u) = g_lb.savedBg0Cnt;
        NDS_REG16(0x0400000Au) = g_lb.savedBg1Cnt;
        NDS_REG16(0x0400000Eu) = g_lb.savedBg3Cnt;
        NDS_REG32(0x04000010u) = g_lb.savedBg0Ofs;
        NDS_REG32(0x04000014u) = g_lb.savedBg1Ofs;
    }
}

static void update_header_belt_if_needed(const char *title) {
    if (!title) return;
    if (g_lb.headerDirty || strncmp(g_lb.lastHeader, title, sizeof(g_lb.lastHeader) - 1) != 0) {
        MenuPatch_PatchHeaderBeltText(title);
        copy_str_safe(g_lb.lastHeader, sizeof(g_lb.lastHeader), title);
        g_lb.headerDirty = 0;
    }
}

/* ---- Rendering Each Lobby Sub-State ---- */

static void draw_signal_bars(int px, int py, int level) {
    int i;
    for (i = 0; i < 3; i++) {
        int h = 5 + i * 4;
        int bx = px + i * 7;
        int by = py + (13 - h);
        uint8_t col = (i < level) ? COL_GREEN_BTN : COL_GRAY_MID;
        canvas_fill_rect(0, bx, by, 5, h, col);
    }
}

static void render_mode_select(void) {
    char nameLabel[28];
    int busy = (g_lb.netPhase == LOBBY_NET_CONNECTING);

    apply_main_mode(0);
    update_header_belt_if_needed("Calc. Battle");
    draw_clean_sub_header_bar();

    /* Sub header: crisp native sharp-rect Back (left) + clean Name badge (right) */
    {
        int pBack = (g_lb.pressId == 100);
        int pName = (g_lb.pressId == 101);
        canvas_draw_header_btn(0, 4, 4, 56, 23,
                               pBack ? COL_RED_DARK : COL_RED_BTN,
                               COL_RED_DARK, COL_WHITE, pBack);
        WebUi_DrawTextCentered(g_lb.textMgr, text_layer_set_px, (void *)0,
                               4, 4 + pBack, 56, 23, "Back", TXT_WHITE);

        snprintf(nameLabel, sizeof(nameLabel), "Name: %s", g_lb.playerName);
        canvas_draw_header_btn(0, 66, 4, 122, 23,
                               pName ? COL_CREAM : COL_WHITE,
                               COL_GREEN_DARK, 0, pName);
        {
            int nw = WebUi_MeasureTextWidth(g_lb.textMgr, nameLabel);
            if (nw <= 112) {
                WebUi_DrawTextCentered(g_lb.textMgr, text_layer_set_px, (void *)0,
                                       66, 4 + pName, 122, 23, nameLabel, TXT_DARK);
            } else {
                WebUi_DrawTextTruncated(g_lb.textMgr, text_layer_set_px, (void *)0,
                                        72, 4 + pName, 23, 110, nameLabel, TXT_DARK);
            }
        }
    }

    /* Body: 3 two-tone Nintendo DS action cards (solid green title band + crisp white subtitle band) */
    {
        char pubSub[32];
        char privSub[32];
        int qc = active_question_count();
        const int cardY[3] = { 44, 110, 176 };
        const char *titles[3] = { "Public Match", "Create Room", "Join Code" };
        const char *subs[3];
        int ci;

        if (qc == 30) {
            snprintf(pubSub, sizeof(pubSub), "Match 2-16 players");
            snprintf(privSub, sizeof(privSub), "Host private room");
        } else {
            snprintf(pubSub, sizeof(pubSub), "x%d (2-16 players)", qc);
            snprintf(privSub, sizeof(privSub), "Host x%d room", qc);
        }
        subs[0] = pubSub;
        subs[1] = privSub;
        subs[2] = "Enter room code";

        for (ci = 0; ci < 3; ci++) {
            int y = cardY[ci];
            int pressed = (g_lb.pressId == 102 + ci);
            int oy = pressed ? 2 : 0;
            uint8_t topFill = busy ? COL_GRAY_MID : (pressed ? COL_GREEN_DARK : COL_GREEN_BTN);
            uint8_t botFill = busy ? COL_GRAY_LT  : (pressed ? COL_MINT_HI : COL_WHITE);
            /* Official 5px rounded two-tone pill card + straight-down (dx=0, dy=+4) drop shadow */
            canvas_draw_twotone_pill_card(0, 12, y, 168, 52, 25, topFill, botFill, COL_GREEN_DARK, pressed);
            /* Crisp white title centered inside top green band */
            WebUi_DrawTextCentered(g_lb.textMgr, text_layer_set_px, (void *)0,
                                   14, y + 2 + oy, 164, 25, titles[ci], TXT_WHITE);
            /* Crisp dark-grey subtitle centered inside bottom white band (y+28 .. y+49) */
            WebUi_DrawTextCentered(g_lb.textMgr, text_layer_set_px, (void *)0,
                                   14, y + 28 + oy, 164, 22, subs[ci],
                                   busy ? TXT_MUTED : TXT_DARK);
        }
    }

    if (busy) {
        WebUi_DrawTextCentered(g_lb.textMgr, text_layer_set_px, (void *)0,
                               12, 234, 168, 18, "Connecting...", TXT_MUTED);
    }
}

static void render_enter_code(void) {
    int i;
    char chStr[2] = { 0, 0 };

    apply_main_mode(1);
    update_header_belt_if_needed("Join Room");
    draw_clean_sub_header_bar();

    /* Main screen: clean white page below 32px header */
    canvas_fill_rect(1, 0, 32, 192, 224, COL_WHITE);
    canvas_fill_rect(1, 6, 36, 180, 42, COL_MINT_BG);
    canvas_fill_rect(1, 6, 78, 180, 1, COL_GREEN_BTN);
    WebUi_DrawTextCentered(g_lb.textMgr, text_layer_set_px, (void *)1,
                           6, 38, 180, 18, "Enter private", TXT_DARK);
    WebUi_DrawTextCentered(g_lb.textMgr, text_layer_set_px, (void *)1,
                           6, 56, 180, 18, "room code:", TXT_DARK);

    /* 4 optically centered code boxes */
    for (i = 0; i < 4; i++) {
        int bx = 12 + i * 44;
        int isCur = (i == g_lb.codeLen);
        canvas_draw_box(1, bx, 92, 36, 40,
                        isCur ? COL_MINT_HI : COL_WHITE,
                        isCur ? COL_GREEN_BTN : COL_GRAY_DARK, 0, 0);
        if (i < g_lb.codeLen) {
            chStr[0] = g_lb.codeBuf[i];
            WebUi_DrawTextCentered(g_lb.textMgr, text_layer_set_px, (void *)1,
                                   bx, 92, 36, 40, chStr, TXT_DARK);
        } else if (isCur) {
            WebUi_DrawTextCentered(g_lb.textMgr, text_layer_set_px, (void *)1,
                                   bx, 92, 36, 40, "_", TXT_GREEN);
        }
    }

    WebUi_DrawTextCentered(g_lb.textMgr, text_layer_set_px, (void *)1,
                           8, 144, 176, 20, "Tap keys or type", TXT_MUTED);

    if (g_lb.netPhase == LOBBY_NET_CONNECTING) {
        canvas_draw_box(1, 12, 178, 168, 34, COL_MINT_BG, COL_GREEN_BTN, 0, 0);
        WebUi_DrawTextCentered(g_lb.textMgr, text_layer_set_px, (void *)1,
                               12, 178, 168, 34, "Joining room...", TXT_GREEN);
    } else if (g_lb.statusMsg[0] != '\0' && g_lb.netPhase == LOBBY_NET_ERROR) {
        canvas_draw_box(1, 8, 176, 176, 44, COL_CREAM, COL_RED_BTN, 0, 0);
        WebUi_DrawTextTruncated(g_lb.textMgr, text_layer_set_px, (void *)1,
                                14, 176, 44, 164, g_lb.statusMsg, TXT_RED);
    }

    /* Sub header: Back ONLY (crisp native DS header button) */
    {
        int pBack = (g_lb.pressId == 200);
        canvas_draw_header_btn(0, 4, 4, 56, 23,
                               pBack ? COL_RED_DARK : COL_RED_BTN,
                               COL_RED_DARK, COL_WHITE, pBack);
        WebUi_DrawTextCentered(g_lb.textMgr, text_layer_set_px, (void *)0,
                               4, 4 + pBack, 56, 23, "Back", TXT_WHITE);
    }

    /* 4x8 keypad: 31 reconciled code keys (0..30) + <- Backspace key (31)
     * 8 cols x 22px + 7 x 1px gaps = 183px, x0 = 4 (4px left, 5px right margin). */
    for (i = 0; i < 32; i++) {
        int col = i & 7;
        int row = i >> 3;
        int kx = 4 + col * 23;
        int ky = 40 + row * 40;
        int pressed = (g_lb.pressId == 220 + i);
        if (i < CODE_KEY_COUNT) {
            canvas_draw_box(0, kx, ky, 22, 36,
                            pressed ? COL_MINT_HI : COL_WHITE,
                            pressed ? COL_GREEN_BTN : COL_GRAY_DARK, 0, 0);
            chStr[0] = CODE_KEYS[i];
            WebUi_DrawTextCentered(g_lb.textMgr, text_layer_set_px, (void *)0,
                                   kx, ky, 22, 36, chStr, TXT_DARK);
        } else {
            /* Cell 31: crisp Backspace (<-) key */
            canvas_draw_box(0, kx, ky, 22, 36,
                            pressed ? COL_CREAM : COL_MINT_BG,
                            COL_RED_DARK, 0, 0);
            draw_backspace_arrow(0, kx, ky, 22, 36, COL_RED_DARK);
        }
    }

    /* Bottom controls: Clear + Join (authentic 5px rounded pills, straight-down shadow) */
    {
        int pClear = (g_lb.pressId == 202);
        int canJoin = (g_lb.codeLen == 4 && g_lb.netPhase != LOBBY_NET_CONNECTING);
        int pJoin = canJoin && (g_lb.pressId == 201);
        canvas_draw_pill_btn(0, 10, 206, 78, 38,
                             pClear ? COL_CREAM : COL_WHITE,
                             COL_RED_DARK, pClear, 1);
        WebUi_DrawTextCentered(g_lb.textMgr, text_layer_set_px, (void *)0,
                               10, 206 + (pClear ? 2 : 0), 78, 38, "Clear", TXT_RED);

        canvas_draw_pill_btn(0, 96, 206, 86, 38,
                             canJoin ? (pJoin ? COL_GREEN_DARK : COL_GREEN_BTN) : COL_GRAY_LT,
                             canJoin ? COL_GREEN_DARK : COL_GRAY_MID, pJoin, canJoin);
        WebUi_DrawTextCentered(g_lb.textMgr, text_layer_set_px, (void *)0,
                               96, 206 + (pJoin ? 2 : 0), 86, 38, "Join",
                               canJoin ? TXT_WHITE : TXT_MUTED);
    }
}

static void render_edit_name(void) {
    char displayBuf[20];
    int r, c;
    char chStr[2] = { 0, 0 };

    apply_main_mode(1);
    update_header_belt_if_needed("Edit Name");
    draw_clean_sub_header_bar();

    /* Main screen: prompt + optically centered name input box */
    canvas_fill_rect(1, 0, 32, 192, 224, COL_WHITE);
    canvas_fill_rect(1, 6, 36, 180, 42, COL_MINT_BG);
    canvas_fill_rect(1, 6, 78, 180, 1, COL_GREEN_BTN);
    WebUi_DrawTextCentered(g_lb.textMgr, text_layer_set_px, (void *)1,
                           6, 38, 180, 18, "Enter display name", TXT_DARK);
    WebUi_DrawTextCentered(g_lb.textMgr, text_layer_set_px, (void *)1,
                           6, 56, 180, 18, "(up to 10 chars):", TXT_MUTED);

    canvas_draw_box(1, 14, 94, 164, 38, COL_MINT_HI, COL_GREEN_BTN, 0, 0);
    if (g_lb.editNameLen < 10) {
        snprintf(displayBuf, sizeof(displayBuf), "%s_", g_lb.editNameBuf);
    } else {
        snprintf(displayBuf, sizeof(displayBuf), "%s", g_lb.editNameBuf);
    }
    WebUi_DrawTextCentered(g_lb.textMgr, text_layer_set_px, (void *)1,
                           14, 94, 164, 38, displayBuf, TXT_DARK);

    WebUi_DrawTextCentered(g_lb.textMgr, text_layer_set_px, (void *)1,
                           8, 146, 176, 20, "Tap keys or type", TXT_MUTED);

    /* Sub header: Cancel ONLY (crisp native DS header button) */
    {
        int pCancel = (g_lb.pressId == 300);
        canvas_draw_header_btn(0, 4, 4, 64, 23,
                               pCancel ? COL_RED_DARK : COL_RED_BTN,
                               COL_RED_DARK, COL_WHITE, pCancel);
        WebUi_DrawTextCentered(g_lb.textMgr, text_layer_set_px, (void *)0,
                               4, 4 + pCancel, 64, 23, "Cancel", TXT_WHITE);
    }

    /* Spacious touch-friendly keypad:
     *   ABC page: 7 cols x 24px (rows 0..2), 5 cols x 21px + a/A + 123 (row 3), 6px outer margins
     *   123 page: 5 cols x 34px (digits & punctuation) + ABC & a/A toggles (row 3) */
    if (!g_lb.editDigits) {
        const char *const *rows = g_lb.editUpper ? NAME_ALPHA_UPPER : NAME_ALPHA_LOWER;
        for (r = 0; r < 3; r++) {
            int ky = 38 + r * 41;
            for (c = 0; c < 7; c++) {
                int kx = 6 + c * 26;
                int kid = 320 + r * 8 + c;
                int pressed = (g_lb.pressId == kid);
                canvas_draw_box(0, kx, ky, 24, 37,
                                pressed ? COL_MINT_HI : COL_WHITE,
                                pressed ? COL_GREEN_BTN : COL_GRAY_DARK, 0, 0);
                chStr[0] = rows[r][c];
                WebUi_DrawTextCentered(g_lb.textMgr, text_layer_set_px, (void *)0,
                                       kx, ky, 24, 37, chStr, TXT_DARK);
            }
        }
        /* Row 3: V W X Y Z (19px wide each, 3px+ padding around W) + spacious a/A (36px) + 123 (35px) */
        for (c = 0; c < 5; c++) {
            int kx = 6 + c * 21;
            int ky = 161;
            int kid = 320 + 24 + c;
            int pressed = (g_lb.pressId == kid);
            canvas_draw_box(0, kx, ky, 19, 37,
                            pressed ? COL_MINT_HI : COL_WHITE,
                            pressed ? COL_GREEN_BTN : COL_GRAY_DARK, 0, 0);
            chStr[0] = rows[3][c];
            WebUi_DrawTextCentered(g_lb.textMgr, text_layer_set_px, (void *)0,
                                   kx, ky, 19, 37, chStr, TXT_DARK);
        }
        /* a/A case toggle (36px wide, crisp 6px inner padding; soft-mint active when lowercase) */
        canvas_draw_box(0, 113, 161, 36, 37,
                        (!g_lb.editUpper) ? COL_MINT_HI : ((g_lb.pressId == 304) ? COL_MINT_BG : COL_WHITE),
                        COL_GREEN_DARK, 0, 0);
        WebUi_DrawTextCentered(g_lb.textMgr, text_layer_set_px, (void *)0,
                               113, 161, 36, 37, "a/A", TXT_GREEN);

        /* 123 mode toggle (35px wide, crisp 6px inner padding) */
        canvas_draw_box(0, 151, 161, 35, 37,
                        (g_lb.pressId == 305) ? COL_MINT_HI : COL_MINT_BG,
                        COL_GREEN_DARK, 0, 0);
        WebUi_DrawTextCentered(g_lb.textMgr, text_layer_set_px, (void *)0,
                               151, 161, 35, 37, "123", TXT_DARK);
    } else {
        for (r = 0; r < 3; r++) {
            int ky = 38 + r * 41;
            for (c = 0; c < 5; c++) {
                int kx = 7 + c * 36;
                int kid = 350 + r * 6 + c;
                int pressed = (g_lb.pressId == kid);
                canvas_draw_box(0, kx, ky, 34, 37,
                                pressed ? COL_MINT_HI : COL_WHITE,
                                pressed ? COL_GREEN_BTN : COL_GRAY_DARK, 0, 0);
                chStr[0] = NAME_DIGIT_ROWS[r][c];
                WebUi_DrawTextCentered(g_lb.textMgr, text_layer_set_px, (void *)0,
                                       kx, ky, 34, 37, chStr, TXT_DARK);
            }
        }
        /* Row 3: spacious ABC return button + a/A toggle */
        canvas_draw_box(0, 7, 161, 86, 37,
                        (g_lb.pressId == 305) ? COL_MINT_BG : COL_MINT_HI,
                        COL_GREEN_DARK, 0, 0);
        WebUi_DrawTextCentered(g_lb.textMgr, text_layer_set_px, (void *)0,
                               7, 161, 86, 37, "ABC", TXT_GREEN);

        canvas_draw_box(0, 97, 161, 88, 37,
                        (!g_lb.editUpper) ? COL_MINT_HI : COL_WHITE,
                        COL_GREEN_DARK, 0, 0);
        WebUi_DrawTextCentered(g_lb.textMgr, text_layer_set_px, (void *)0,
                               97, 161, 88, 37, g_lb.editUpper ? "Case: ABC" : "Case: abc", TXT_GREEN);
    }

    /* Bottom controls: Space, Del, OK (authentic 5px rounded pills, straight-down shadow) */
    {
        int pSp = (g_lb.pressId == 302);
        int pDl = (g_lb.pressId == 303);
        int pOk = (g_lb.pressId == 301);
        canvas_draw_pill_btn(0, 6, 206, 62, 38,
                             pSp ? COL_MINT_HI : COL_WHITE,
                             COL_GRAY_DARK, pSp, 1);
        WebUi_DrawTextCentered(g_lb.textMgr, text_layer_set_px, (void *)0,
                               6, 206 + (pSp ? 2 : 0), 62, 38, "Space", TXT_DARK);

        canvas_draw_pill_btn(0, 74, 206, 48, 38,
                             pDl ? COL_CREAM : COL_WHITE,
                             COL_RED_DARK, pDl, 1);
        WebUi_DrawTextCentered(g_lb.textMgr, text_layer_set_px, (void *)0,
                               74, 206 + (pDl ? 2 : 0), 48, 38, "Del", TXT_RED);

        canvas_draw_pill_btn(0, 128, 206, 58, 38,
                             pOk ? COL_GREEN_DARK : COL_GREEN_BTN,
                             COL_GREEN_DARK, pOk, 1);
        WebUi_DrawTextCentered(g_lb.textMgr, text_layer_set_px, (void *)0,
                               128, 206 + (pOk ? 2 : 0), 58, 38, "OK", TXT_WHITE);
    }
}

static void render_waiting_room(void) {
    char hdr[24];
    char statusLine[40];
    char countLine[32];
    int i;

    apply_main_mode(1);
    if (g_lb.isPrivate && g_lb.roomCode[0] != '\0') {
        snprintf(hdr, sizeof(hdr), "Room: %.6s", g_lb.roomCode);
    } else {
        snprintf(hdr, sizeof(hdr), "Public Match");
    }
    update_header_belt_if_needed(hdr);
    draw_clean_sub_header_bar();

    /* ---- Main (left) screen: Padded status bar + 2x8 16-Player Roster ---- */
    canvas_fill_rect(1, 0, 32, 192, 224, COL_WHITE);

    /* Status bar with 3px clean clearance below header belt and 6px right margin */
    canvas_fill_rect(1, 4, 34, 184, 20, COL_MINT_BG);
    canvas_fill_rect(1, 4, 54, 184, 1, COL_GREEN_BTN);
    if (g_lb.netPhase == LOBBY_NET_COUNTDOWN && g_lb.countdownSec >= 0) {
        snprintf(statusLine, sizeof(statusLine), "Starts in %ds!", g_lb.countdownSec);
    } else if (g_lb.netPhase == LOBBY_NET_CONNECTING) {
        snprintf(statusLine, sizeof(statusLine), "Connecting...");
    } else if (g_lb.playerCount < 2) {
        snprintf(statusLine, sizeof(statusLine), "Need 2+ players");
    } else if (g_lb.isPrivate) {
        snprintf(statusLine, sizeof(statusLine), g_lb.isHost ? "Ready to start!" : "Wait for host...");
    } else {
        snprintf(statusLine, sizeof(statusLine), "Get ready!");
    }
    {
        char modeTag[12];
        int xw, xx;
        snprintf(modeTag, sizeof(modeTag), "x%d", active_question_count());
        xw = WebUi_MeasureTextWidth(g_lb.textMgr, modeTag);
        xx = 184 - xw - 4;
        WebUi_DrawTextTruncated(g_lb.textMgr, text_layer_set_px, (void *)1,
                                8, 33, 20, xx - 12, statusLine,
                                (g_lb.netPhase == LOBBY_NET_COUNTDOWN) ? TXT_RED : TXT_DARK);
        WebUi_DrawTextTruncated(g_lb.textMgr, text_layer_set_px, (void *)1,
                                xx, 33, 20, xw + 2, modeTag, TXT_GREEN);
    }

    /* 2 columns x 8 rows = 16 player cards with generous stripe padding + 8 distinct hues */
    for (i = 0; i < WEB_NET_MAX_PLAYERS; i++) {
        int col = i / 8;
        int row = i % 8;
        int sx = 4 + col * 94;
        int sy = 58 + row * 24;
        const WebNetPlayer *pl = WebNet_GetRosterSlot(i);
        int occupied = (pl != 0 && pl->present != 0);

        if (occupied) {
            int isMe = (i == g_lb.myAid);
            int isHostSlot = (g_lb.isPrivate && g_lb.isHost && isMe) || (g_lb.isPrivate && i == 0 && !g_lb.isHost);
            char nm[20];
            int maxNameW;
            canvas_draw_box(1, sx, sy, 90, 22,
                            isMe ? COL_MINT_HI : COL_WHITE,
                            isMe ? COL_GREEN_BTN : COL_GRAY_MID, 0, 0);
            /* Distinct player hue stripe (3px wide at sx+2..sx+4) */
            canvas_fill_rect(1, sx + 2, sy + 3, 3, 16, slot_stripe_pal(i));
            if (isHostSlot) {
                snprintf(nm, sizeof(nm), "*%s", pl->name);
            } else {
                snprintf(nm, sizeof(nm), "%s", pl->name);
            }
            /* Name starts at sx+8 (3px clean gap from stripe); checkmark clears right border by 2px */
            maxNameW = pl->ready ? 64 : 78;
            WebUi_DrawTextTruncated(g_lb.textMgr, text_layer_set_px, (void *)1,
                                    sx + 8, sy, 22, maxNameW, nm,
                                    isMe ? TXT_GREEN : TXT_DARK);
            if (pl->ready) {
                canvas_fill_rect(1, sx + 74, sy + 5, 12, 12, COL_GREEN_BTN);
                draw_checkmark(1, sx + 75, sy + 6, COL_WHITE);
            }
        } else {
            canvas_draw_box(1, sx, sy, 90, 22, COL_GRAY_LT, COL_GRAY_MID, 0, 0);
            WebUi_DrawTextCentered(g_lb.textMgr, text_layer_set_px, (void *)1,
                                   sx, sy, 90, 22, "---", TXT_MUTED);
        }
    }

    /* ---- Sub (right) screen: Native DS Header Leave, Signal, Aligned Cards & Pill Buttons ---- */
    {
        int pLeave = (g_lb.pressId == 400);
        canvas_draw_header_btn(0, 4, 4, 64, 23,
                               pLeave ? COL_RED_DARK : COL_RED_BTN,
                               COL_RED_DARK, COL_WHITE, pLeave);
        WebUi_DrawTextCentered(g_lb.textMgr, text_layer_set_px, (void *)0,
                               4, 5 + pLeave, 64, 22, "Leave", TXT_WHITE);
    }

    draw_signal_bars(164, 9, WebNet_GetLinkLevel());
    if (g_lb.rttMs >= 0) {
        char pingBuf[16];
        int pw;
        snprintf(pingBuf, sizeof(pingBuf), "%dms", g_lb.rttMs);
        pw = WebUi_MeasureTextWidth(g_lb.textMgr, pingBuf);
        WebUi_DrawTextTruncated(g_lb.textMgr, text_layer_set_px, (void *)0,
                                158 - pw, 4, 23, pw + 2, pingBuf, TXT_DARK);
    }

    /* Center player counter + room code card (aligned strictly to x=14, w=164 matching all buttons below!) */
    canvas_draw_pill_btn(0, 14, 38, 164, 52, COL_MINT_BG, COL_GREEN_DARK, 0, 0);
    snprintf(countLine, sizeof(countLine), "%d / 16 Players", g_lb.playerCount);
    WebUi_DrawTextCentered(g_lb.textMgr, text_layer_set_px, (void *)0,
                           18, 43, 156, 20, countLine, TXT_DARK);
    if (g_lb.isPrivate && g_lb.roomCode[0] != '\0') {
        snprintf(statusLine, sizeof(statusLine), "Code: %.6s", g_lb.roomCode);
        WebUi_DrawTextCentered(g_lb.textMgr, text_layer_set_px, (void *)0,
                               18, 65, 156, 20, statusLine, TXT_GREEN);
    } else {
        snprintf(statusLine, sizeof(statusLine), "Calc Battle x%d", active_question_count());
        WebUi_DrawTextCentered(g_lb.textMgr, text_layer_set_px, (void *)0,
                               18, 65, 156, 20, statusLine, TXT_MUTED);
    }

    /* 1. Ready / Ready! toggle (uniform 10px gap: y=100..140, straight-down #BDBDBD shadow) */
    {
        int rdy = g_lb.localReady;
        int pRdy = (g_lb.pressId == 401);
        int oy = pRdy ? 2 : 0;
        canvas_draw_pill_btn(0, 14, 100, 164, 40,
                             rdy ? COL_MINT_HI : (pRdy ? COL_MINT_BG : COL_WHITE),
                             COL_GREEN_DARK, pRdy, 1);
        if (rdy) {
            int tw = WebUi_MeasureTextWidth(g_lb.textMgr, "Ready!");
            int totalW = 16 + tw;
            int x0 = 14 + (164 - totalW) / 2;
            draw_checkmark(0, x0, 115 + oy, COL_GREEN_DARK);
            WebUi_DrawTextTruncated(g_lb.textMgr, text_layer_set_px, (void *)0,
                                    x0 + 16, 100 + oy, 40, tw + 4, "Ready!", TXT_GREEN);
        } else {
            WebUi_DrawTextCentered(g_lb.textMgr, text_layer_set_px, (void *)0,
                                   14, 100 + oy, 164, 40, "Ready", TXT_GREEN);
        }
    }

    /* 2. Private Room controls: Start Match (host) + Copy Link */
    if (g_lb.isPrivate) {
        if (g_lb.isHost) {
            int canStart = (g_lb.playerCount >= 2 && g_lb.netPhase == LOBBY_NET_WAITING);
            int pStart = canStart && (g_lb.pressId == 402);
            canvas_draw_pill_btn(0, 14, 150, 164, 38,
                                 canStart ? (pStart ? COL_GREEN_DARK : COL_GREEN_BTN) : COL_GRAY_LT,
                                 canStart ? COL_GREEN_DARK : COL_GRAY_MID, pStart, canStart);
            WebUi_DrawTextCentered(g_lb.textMgr, text_layer_set_px, (void *)0,
                                   14, 150 + (pStart ? 2 : 0), 164, 38, "Start Match",
                                   canStart ? TXT_WHITE : TXT_MUTED);
        } else {
            canvas_draw_pill_btn(0, 14, 150, 164, 38, COL_GRAY_LT, COL_GRAY_MID, 0, 0);
            WebUi_DrawTextCentered(g_lb.textMgr, text_layer_set_px, (void *)0,
                                   14, 150, 164, 38, "Host starts match", TXT_MUTED);
        }

        {
            int copied = (g_lb.copiedTimer > 0);
            int pCopy = (g_lb.pressId == 403);
            canvas_draw_pill_btn(0, 14, 198, 164, 38,
                                 copied ? COL_MINT_HI : (pCopy ? COL_MINT_BG : COL_WHITE),
                                 COL_GREEN_DARK, pCopy, 1);
            WebUi_DrawTextCentered(g_lb.textMgr, text_layer_set_px, (void *)0,
                                   14, 198 + (pCopy ? 2 : 0), 164, 38,
                                   copied ? "Copied!" : "Copy Link",
                                   copied ? TXT_GREEN : TXT_DARK);
        }
    } else {
        /* Public Match: Keep Playing pill (stay queued in background!) + clean unboxed muted hint */
        if (g_lb.netPhase == LOBBY_NET_WAITING) {
            int pBg = (g_lb.pressId == 404);
            canvas_draw_pill_btn(0, 14, 150, 164, 38,
                                 pBg ? COL_MINT_HI : COL_WHITE,
                                 COL_GREEN_DARK, pBg, 1);
            WebUi_DrawTextCentered(g_lb.textMgr, text_layer_set_px, (void *)0,
                                   14, 150 + (pBg ? 2 : 0), 164, 38, "Keep Playing", TXT_DARK);
        } else {
            canvas_draw_pill_btn(0, 14, 150, 164, 38, COL_MINT_BG, COL_GRAY_MID, 0, 0);
            WebUi_DrawTextCentered(g_lb.textMgr, text_layer_set_px, (void *)0,
                                   18, 150, 156, 38, "Get ready!", TXT_GREEN);
        }

        /* Plain unboxed muted hint text (no fake button border!) */
        WebUi_DrawTextCentered(g_lb.textMgr, text_layer_set_px, (void *)0,
                               18, 204, 156, 18, "Tap Ready to", TXT_MUTED);
        WebUi_DrawTextCentered(g_lb.textMgr, text_layer_set_px, (void *)0,
                               18, 222, 156, 18, "start sooner!", TXT_MUTED);
    }
}

static void lobby_redraw(void) {
    uint8_t *sub_bg3  = &g_nds_vram[NDS_VRAM_SUB_BG_OFF  + LOBBY_SUB_BG3_CHR_OFF];
    uint8_t *sub_bg2  = &g_nds_vram[NDS_VRAM_SUB_BG_OFF  + LOBBY_SUB_BG2_CHR_OFF];
    uint8_t *main_bg1 = &g_nds_vram[NDS_VRAM_MAIN_BG_OFF + LOBBY_MAIN_BG1_CHR_OFF];
    uint8_t *main_bg0 = &g_nds_vram[NDS_VRAM_MAIN_BG_OFF + LOBBY_MAIN_BG0_CHR_OFF];
    if (!g_lb.active || !g_lb.textMgr) return;

    memset(sub_bg3, 0, 32 * 24 * 32);
    memset(sub_bg2, 0, 32 * 24 * 32);
    if (g_lb.subState != LOBBY_SUB_MODE_SELECT) {
        memset(main_bg1, 0, 32 * 24 * 32);
        memset(main_bg0, 0, 32 * 24 * 32);
    }

    switch (g_lb.subState) {
    case LOBBY_SUB_MODE_SELECT:
        render_mode_select();
        break;
    case LOBBY_SUB_ENTER_CODE:
        render_enter_code();
        break;
    case LOBBY_SUB_EDIT_NAME:
        render_edit_name();
        break;
    case LOBBY_SUB_WAITING_ROOM:
        render_waiting_room();
        break;
    default:
        break;
    }

    g_lb.dirty = 0;
}

/* ---- Touch Hit-Testing Helpers ---- */

static inline int hit_box(int px, int py, int x, int y, int w, int h) {
    return (px >= x && px < x + w && py >= y && py < y + h);
}

static void trigger_press(int id, int sfx) {
    g_lb.pressId = id;
    g_lb.pressTimer = 8;
    g_lb.dirty = 1;
    if (sfx >= 0) Audio_PlaySfx(sfx);
}

static int handle_touch_tap(int px, int py) {
    int i, r, c;

    switch (g_lb.subState) {
    case LOBBY_SUB_MODE_SELECT:
        if (hit_box(px, py, 2, 0, 60, 32)) {
            trigger_press(100, 0);
            if (g_lb.netPhase != LOBBY_NET_IDLE) {
                enqueue_action(LOBBY_ACT_LEAVE, "");
            }
            return SCENE_WIRELESS_MENU;
        }
        if (hit_box(px, py, 64, 0, 126, 32)) {
            trigger_press(101, 0x13);
            copy_str_safe(g_lb.editNameBuf, sizeof(g_lb.editNameBuf), g_lb.playerName);
            g_lb.editNameLen = (int)strlen(g_lb.editNameBuf);
            g_lb.editDigits = 0;
            g_lb.editUpper = (g_lb.editNameLen == 0) ? 1 : 0;
            g_lb.subState = LOBBY_SUB_EDIT_NAME;
            g_lb.headerDirty = 1;
            g_lb.dirty = 1;
            return 0;
        }
        if (g_lb.netPhase == LOBBY_NET_CONNECTING) return 0;
        if (hit_box(px, py, 12, 44, 168, 52)) {
            trigger_press(102, 0x13);
            g_lb.netPhase = LOBBY_NET_CONNECTING;
            set_bubble_message("Connecting to a\nPublic Match...\nPlease wait a moment.");
            enqueue_action(LOBBY_ACT_JOIN_PUBLIC, active_mode_str());
            return 0;
        }
        if (hit_box(px, py, 12, 110, 168, 52)) {
            trigger_press(103, 0x13);
            g_lb.netPhase = LOBBY_NET_CONNECTING;
            set_bubble_message("Creating a Private\nRoom...\nPlease wait a moment.");
            enqueue_action(LOBBY_ACT_CREATE_PRIV, active_mode_str());
            return 0;
        }
        if (hit_box(px, py, 12, 176, 168, 52)) {
            trigger_press(104, 0x13);
            g_lb.codeBuf[0] = '\0';
            g_lb.codeLen = 0;
            g_lb.statusMsg[0] = '\0';
            if (g_lb.netPhase == LOBBY_NET_ERROR) g_lb.netPhase = LOBBY_NET_IDLE;
            g_lb.subState = LOBBY_SUB_ENTER_CODE;
            g_lb.headerDirty = 1;
            g_lb.dirty = 1;
            return 0;
        }
        break;

    case LOBBY_SUB_ENTER_CODE:
        if (hit_box(px, py, 2, 0, 60, 32)) {
            trigger_press(200, 0);
            g_lb.subState = LOBBY_SUB_MODE_SELECT;
            g_lb.headerDirty = 1;
            g_lb.dirty = 1;
            return 0;
        }
        if (hit_box(px, py, 96, 206, 86, 38)) {
            if (g_lb.codeLen == 4 && g_lb.netPhase != LOBBY_NET_CONNECTING) {
                trigger_press(201, 0x13);
                g_lb.netPhase = LOBBY_NET_CONNECTING;
                g_lb.statusMsg[0] = '\0';
                enqueue_action(LOBBY_ACT_JOIN_PRIV, g_lb.codeBuf);
            }
            return 0;
        }
        if (hit_box(px, py, 10, 206, 78, 38)) {
            /* Clear button */
            if (g_lb.codeLen > 0) {
                g_lb.codeBuf[0] = '\0';
                g_lb.codeLen = 0;
                trigger_press(202, 0);
            }
            return 0;
        }
        for (i = 0; i < 32; i++) {
            int col = i & 7;
            int row = i >> 3;
            int kx = 4 + col * 23;
            int ky = 40 + row * 40;
            if (hit_box(px, py, kx, ky, 22, 36)) {
                if (i < CODE_KEY_COUNT) {
                    if (g_lb.codeLen < 4) {
                        g_lb.codeBuf[g_lb.codeLen++] = CODE_KEYS[i];
                        g_lb.codeBuf[g_lb.codeLen] = '\0';
                        trigger_press(220 + i, 0x13);
                    }
                } else {
                    /* Cell 31: <- Backspace */
                    if (g_lb.codeLen > 0) {
                        g_lb.codeBuf[--g_lb.codeLen] = '\0';
                        trigger_press(220 + i, 0);
                    }
                }
                return 0;
            }
        }
        break;

    case LOBBY_SUB_EDIT_NAME:
        if (hit_box(px, py, 2, 0, 68, 32)) {
            trigger_press(300, 0);
            g_lb.subState = LOBBY_SUB_MODE_SELECT;
            g_lb.headerDirty = 1;
            g_lb.dirty = 1;
            return 0;
        }
        if (hit_box(px, py, 128, 206, 58, 38)) {
            trigger_press(301, 0x13);
            if (g_lb.editNameLen > 0) {
                copy_str_safe(g_lb.playerName, sizeof(g_lb.playerName), g_lb.editNameBuf);
                WebNet_SetOwnerInfo(g_lb.playerName, 2);
                enqueue_action(LOBBY_ACT_SET_NAME, g_lb.playerName);
            }
            g_lb.subState = LOBBY_SUB_MODE_SELECT;
            g_lb.headerDirty = 1;
            g_lb.dirty = 1;
            return 0;
        }
        if (hit_box(px, py, 6, 206, 62, 38)) {
            if (g_lb.editNameLen > 0 && g_lb.editNameLen < 10) {
                g_lb.editNameBuf[g_lb.editNameLen++] = ' ';
                g_lb.editNameBuf[g_lb.editNameLen] = '\0';
                trigger_press(302, 0x13);
            }
            return 0;
        }
        if (hit_box(px, py, 74, 206, 48, 38)) {
            if (g_lb.editNameLen > 0) {
                g_lb.editNameBuf[--g_lb.editNameLen] = '\0';
                if (g_lb.editNameLen == 0) g_lb.editUpper = 1;
                trigger_press(303, 0);
            }
            return 0;
        }
        if (!g_lb.editDigits) {
            const char *const *rows = g_lb.editUpper ? NAME_ALPHA_UPPER : NAME_ALPHA_LOWER;
            for (r = 0; r < 3; r++) {
                int ky = 38 + r * 41;
                for (c = 0; c < 7; c++) {
                    int kx = 6 + c * 26;
                    if (hit_box(px, py, kx, ky, 24, 37)) {
                        if (g_lb.editNameLen < 10) {
                            int wasEmpty = (g_lb.editNameLen == 0);
                            g_lb.editNameBuf[g_lb.editNameLen++] = rows[r][c];
                            g_lb.editNameBuf[g_lb.editNameLen] = '\0';
                            if (wasEmpty && g_lb.editUpper) g_lb.editUpper = 0;
                            trigger_press(320 + r * 8 + c, 0x13);
                        }
                        return 0;
                    }
                }
            }
            for (c = 0; c < 5; c++) {
                int kx = 6 + c * 21;
                if (hit_box(px, py, kx, 161, 19, 37)) {
                    if (g_lb.editNameLen < 10) {
                        int wasEmpty = (g_lb.editNameLen == 0);
                        g_lb.editNameBuf[g_lb.editNameLen++] = rows[3][c];
                        g_lb.editNameBuf[g_lb.editNameLen] = '\0';
                        if (wasEmpty && g_lb.editUpper) g_lb.editUpper = 0;
                        trigger_press(320 + 24 + c, 0x13);
                    }
                    return 0;
                }
            }
            if (hit_box(px, py, 113, 161, 36, 37)) {
                g_lb.editUpper ^= 1;
                trigger_press(304, 0x13);
                return 0;
            }
            if (hit_box(px, py, 151, 161, 35, 37)) {
                g_lb.editDigits = 1;
                trigger_press(305, 0x13);
                return 0;
            }
        } else {
            for (r = 0; r < 3; r++) {
                int ky = 38 + r * 41;
                for (c = 0; c < 5; c++) {
                    int kx = 7 + c * 36;
                    if (hit_box(px, py, kx, ky, 34, 37)) {
                        if (g_lb.editNameLen < 10) {
                            g_lb.editNameBuf[g_lb.editNameLen++] = NAME_DIGIT_ROWS[r][c];
                            g_lb.editNameBuf[g_lb.editNameLen] = '\0';
                            trigger_press(350 + r * 6 + c, 0x13);
                        }
                        return 0;
                    }
                }
            }
            if (hit_box(px, py, 7, 161, 86, 37)) {
                g_lb.editDigits = 0;
                trigger_press(305, 0x13);
                return 0;
            }
            if (hit_box(px, py, 97, 161, 88, 37)) {
                g_lb.editUpper ^= 1;
                trigger_press(304, 0x13);
                return 0;
            }
        }
        break;

    case LOBBY_SUB_WAITING_ROOM:
        if (hit_box(px, py, 2, 0, 64, 32)) {
            trigger_press(400, 0);
            enqueue_action(LOBBY_ACT_LEAVE, "");
            g_lb.netPhase = LOBBY_NET_IDLE;
            g_lb.localReady = 0;
            g_lb.roomCode[0] = '\0';
            g_lb.subState = LOBBY_SUB_MODE_SELECT;
            set_bubble_message("Pick Public Match to race now, or play with friends!");
            g_lb.headerDirty = 1;
            g_lb.dirty = 1;
            return 0;
        }
        if (hit_box(px, py, 14, 100, 164, 40)) {
            g_lb.localReady ^= 1;
            trigger_press(401, 0x13);
            enqueue_action(LOBBY_ACT_SET_READY, g_lb.localReady ? "1" : "0");
            return 0;
        }
        if (!g_lb.isPrivate && g_lb.netPhase == LOBBY_NET_WAITING && hit_box(px, py, 14, 150, 164, 38)) {
            trigger_press(404, 0x13);
            enqueue_action(LOBBY_ACT_MINIMIZE_BG, "");
            return 0;
        }
        if (g_lb.isPrivate && g_lb.isHost && hit_box(px, py, 14, 150, 164, 38)) {
            if (g_lb.playerCount >= 2 && g_lb.netPhase == LOBBY_NET_WAITING) {
                trigger_press(402, 0x13);
                enqueue_action(LOBBY_ACT_HOST_START, "");
            }
            return 0;
        }
        if (g_lb.isPrivate && hit_box(px, py, 14, 198, 164, 38)) {
            trigger_press(403, 0x13);
            g_lb.copiedTimer = 120;
            enqueue_action(LOBBY_ACT_COPY_LINK, g_lb.roomCode);
            return 0;
        }
        break;

    default:
        break;
    }

    return 0;
}

/* ---- Public Lifecycle & Bridge API ---- */

void WebLobby_ResetAll(void) {
    memset(&g_lb, 0, sizeof(g_lb));
    copy_str_safe(g_lb.playerName, sizeof(g_lb.playerName), "Player");
    g_lb.myAid = -1;
    g_lb.countdownSec = -1;
    g_lb.rttMs = -1;
    copy_str_safe(g_lb.bubbleMsg, sizeof(g_lb.bubbleMsg),
                  "Pick Public Match to race now, or play with friends!");
}

void WebLobby_Init(void *docDialogPtr) {
    uint16_t *main_bg1_scr = (uint16_t *)&g_nds_vram[NDS_VRAM_MAIN_BG_OFF + LOBBY_MAIN_BG1_SCR_OFF];
    uint16_t *main_bg0_scr = (uint16_t *)&g_nds_vram[NDS_VRAM_MAIN_BG_OFF + LOBBY_MAIN_BG0_SCR_OFF];
    uint16_t *sub_bg3_scr  = (uint16_t *)&g_nds_vram[NDS_VRAM_SUB_BG_OFF  + LOBBY_SUB_BG3_SCR_OFF];
    uint16_t *sub_bg2_scr  = (uint16_t *)&g_nds_vram[NDS_VRAM_SUB_BG_OFF  + LOBBY_SUB_BG2_SCR_OFF];
    uint16_t *main_pal14   = (uint16_t *)&g_nds_pal[14 * 32];
    uint16_t *main_pal15   = (uint16_t *)&g_nds_pal[15 * 32];
    uint16_t *sub_pal14    = (uint16_t *)&g_nds_pal[0x400 + 14 * 32];
    uint16_t *sub_pal15    = (uint16_t *)&g_nds_pal[0x400 + 15 * 32];
    int tx, ty;
    void *tm;

    (void)docDialogPtr;
    WebLobby_Destroy();

    if (g_lb.playerName[0] == '\0') {
        copy_str_safe(g_lb.playerName, sizeof(g_lb.playerName), "Player");
    }

    g_lb.savedDispcnt   = NDS_REG32(0x04000000u);
    g_lb.savedBg0Cnt    = NDS_REG16(0x04000008u);
    g_lb.savedBg1Cnt    = NDS_REG16(0x0400000Au);
    g_lb.savedBg3Cnt    = NDS_REG16(0x0400000Eu);
    g_lb.savedBg0Ofs    = NDS_REG32(0x04000010u);
    g_lb.savedBg1Ofs    = NDS_REG32(0x04000014u);
    g_lb.lastLeftHanded = g_IsLeftHanded;
    g_lb.mainIsCard     = 0;

    /* Load general_eu_14.NFTR via TextMgr for exact runtime glyph lookup & metrics */
    tm = AppHeap_AllocObj(0xf8);
    if (tm != 0) {
        void *mChr = (void *)&g_nds_vram[NDS_VRAM_MAIN_BG_OFF + LOBBY_MAIN_BG0_CHR_OFF];
        void *mScr = (void *)&g_nds_vram[NDS_VRAM_MAIN_BG_OFF + LOBBY_MAIN_BG0_SCR_OFF];
        void *sChr = (void *)&g_nds_vram[NDS_VRAM_SUB_BG_OFF  + LOBBY_SUB_BG2_CHR_OFF];
        void *sScr = (void *)&g_nds_vram[NDS_VRAM_SUB_BG_OFF  + LOBBY_SUB_BG2_SCR_OFF];
        tm = TextMgr_Create(tm,
                            (int32_t)(uintptr_t)mChr, (int32_t)(uintptr_t)mScr, 15,
                            (int32_t)(uintptr_t)sChr, (int32_t)(uintptr_t)sScr, 15,
                            2, 1, "/data/Text/general_eu_14.NFTR");
    }
    g_lb.textMgr = tm;

    /* Configure crisp 4bpp backdrop (Main=8-hue stripes, Sub=buttons) & 5-color NFTR text */
    init_main_backdrop_palette(main_pal14);
    init_backdrop_palette(sub_pal14);
    init_text_palette(main_pal15);
    init_text_palette(sub_pal15);

    /* 1:1 32x24 tile maps for Main BG0/BG1 and Sub BG2/BG3 (clear rows 24..31 cleanly) */
    for (ty = 0; ty < 24; ty++) {
        for (tx = 0; tx < 32; tx++) {
            uint16_t tile = (uint16_t)(ty * 32 + tx);
            main_bg1_scr[tile] = (uint16_t)((14u << 12) | tile);
            main_bg0_scr[tile] = (uint16_t)((15u << 12) | tile);
            sub_bg3_scr[tile]  = (uint16_t)((14u << 12) | tile);
            sub_bg2_scr[tile]  = (uint16_t)((15u << 12) | tile);
        }
    }
    memset(&main_bg1_scr[24 * 32], 0, 8 * 32 * sizeof(uint16_t));
    memset(&main_bg0_scr[24 * 32], 0, 8 * 32 * sizeof(uint16_t));
    memset(&sub_bg3_scr[24 * 32],  0, 8 * 32 * sizeof(uint16_t));
    memset(&sub_bg2_scr[24 * 32],  0, 8 * 32 * sizeof(uint16_t));

    /* Configure Sub BG2 (Text prio 0) + Sub BG3 (Buttons & solid mint header prio 1)
     * and zero their scroll offsets (native Left-Handed mode leaves VOFS=64). */
    NDS_REG16(0x04001008u) = (uint16_t)((NDS_REG16(0x04001008u) & ~3u) | 2u);
    NDS_REG16(0x0400100Cu) = (uint16_t)((5u << 2) | (5u << 8) | 0u);
    NDS_REG16(0x0400100Eu) = (uint16_t)((3u << 2) | (4u << 8) | 1u);
    NDS_REG32(0x04001018u) = 0u; /* Sub BG2 HOFS/VOFS = 0 */
    NDS_REG32(0x0400101Cu) = 0u; /* Sub BG3 HOFS/VOFS = 0 */
    NDS_REG32(0x04001000u) = (NDS_REG32(0x04001000u) & ~0x1F00u) | 0x0D00u;

    {
        int td = 0;
        hle_input_get_touch(&td, 0, 0);
        g_lb.active = 1;
        g_lb.prevTouchDown = td ? 1 : 0;
    }
    g_lb.pressId = -1;
    g_lb.pressTimer = 0;
    g_lb.copiedTimer = 0;
    g_lb.headerDirty = 1;
    g_lb.lastHeader[0] = '\0';
    g_lb.bubbleDirty = 0;

    if (g_lb.pendingInviteCode[0] != '\0') {
        copy_str_safe(g_lb.codeBuf, sizeof(g_lb.codeBuf), g_lb.pendingInviteCode);
        g_lb.codeLen = (int)strlen(g_lb.codeBuf);
        g_lb.pendingInviteCode[0] = '\0';
        g_lb.pendingOpenAction = 0;
        g_lb.subState = LOBBY_SUB_ENTER_CODE;
        g_lb.netPhase = LOBBY_NET_CONNECTING;
        enqueue_action(LOBBY_ACT_JOIN_PRIV, g_lb.codeBuf);
    } else if (g_lb.pendingOpenAction == 1) {
        g_lb.pendingOpenAction = 0;
        g_lb.subState = LOBBY_SUB_MODE_SELECT;
        g_lb.netPhase = LOBBY_NET_CONNECTING;
        set_bubble_message("Creating a Private\nRoom...\nPlease wait a moment.");
        enqueue_action(LOBBY_ACT_CREATE_PRIV, active_mode_str());
    } else if (g_lb.pendingOpenAction == 2) {
        g_lb.pendingOpenAction = 0;
        g_lb.codeBuf[0] = '\0';
        g_lb.codeLen = 0;
        g_lb.statusMsg[0] = '\0';
        if (g_lb.netPhase == LOBBY_NET_ERROR) g_lb.netPhase = LOBBY_NET_IDLE;
        g_lb.subState = LOBBY_SUB_ENTER_CODE;
    } else if (g_lb.pendingPlayAgainReturn ||
               g_lb.netPhase == LOBBY_NET_WAITING ||
               g_lb.netPhase == LOBBY_NET_COUNTDOWN) {
        g_lb.pendingPlayAgainReturn = 0;
        g_lb.subState = LOBBY_SUB_WAITING_ROOM;
    } else {
        g_lb.subState = LOBBY_SUB_MODE_SELECT;
        g_lb.localReady = 0;
        if (g_lb.netPhase != LOBBY_NET_ERROR) {
            set_bubble_message("Pick Public Match to race now, or play with friends!");
        }
    }

    g_lb.dirty = 1;
    lobby_redraw();
}

void WebLobby_Destroy(void) {
    if (g_lb.textMgr != 0) {
        TextMgr_Destroy(g_lb.textMgr);
        AppHeap_FreeObj(g_lb.textMgr);
        g_lb.textMgr = 0;
    }
    g_lb.active = 0;
    g_lb.mainIsCard = 0;
}

int WebLobby_Update(void *docDialogPtr) {
    int downNow, tapped = 0, exitScene = 0;
    if (!g_lb.active) return 0;

    NDS_REG32(0x04001000u) = (NDS_REG32(0x04001000u) & ~0x1F00u) | 0x0D00u;
    NDS_REG32(0x04001018u) = 0u; /* Sub BG2 HOFS/VOFS = 0 */
    NDS_REG32(0x0400101Cu) = 0u; /* Sub BG3 HOFS/VOFS = 0 */
    if (g_lb.mainIsCard) {
        NDS_REG32(0x04000010u) = 0u; /* Main BG0 HOFS/VOFS = 0 */
        NDS_REG32(0x04000014u) = 0u; /* Main BG1 HOFS/VOFS = 0 */
    }
    if (g_lb.lastLeftHanded != g_IsLeftHanded) {
        g_lb.lastLeftHanded = g_IsLeftHanded;
        g_lb.headerDirty = 1;
        g_lb.dirty = 1;
    }

    if (g_lb.pressTimer > 0) {
        g_lb.pressTimer--;
        if (g_lb.pressTimer == 0) {
            g_lb.pressId = -1;
            g_lb.dirty = 1;
        }
    }
    if (g_lb.copiedTimer > 0) {
        g_lb.copiedTimer--;
        if (g_lb.copiedTimer == 0) {
            g_lb.dirty = 1;
        }
    }

    if (g_lb.subState == LOBBY_SUB_MODE_SELECT && g_lb.bubbleDirty && docDialogPtr != 0) {
        DocDialog_SetImmediateMsg(docDialogPtr, g_lb.bubbleMsg);
        g_lb.bubbleDirty = 0;
    }

    {
        int tx = 0, ty = 0;
        hle_input_get_touch(&downNow, &tx, &ty);
        if (downNow && !g_lb.prevTouchDown && g_FadeMode == 0) {
            tapped = 1;
        }
        g_lb.prevTouchDown = downNow;

        if (tapped) {
            int px = g_IsLeftHanded ? (191 - ty) : ty;
            int py = g_IsLeftHanded ? tx : (255 - tx);
            exitScene = handle_touch_tap(px, py);
        }
    }

    if (exitScene == 0 && (g_PadTriggered & 0x0002u) && g_FadeMode == 0) {
        if (g_lb.subState == LOBBY_SUB_MODE_SELECT) {
            Audio_PlaySfx(0);
            if (g_lb.netPhase != LOBBY_NET_IDLE) enqueue_action(LOBBY_ACT_LEAVE, "");
            exitScene = SCENE_WIRELESS_MENU;
        } else if (g_lb.subState == LOBBY_SUB_ENTER_CODE || g_lb.subState == LOBBY_SUB_EDIT_NAME) {
            Audio_PlaySfx(0);
            g_lb.subState = LOBBY_SUB_MODE_SELECT;
            g_lb.headerDirty = 1;
            g_lb.dirty = 1;
        }
    }

    if (g_lb.dirty) {
        lobby_redraw();
    }
    return exitScene;
}

const char *WebLobby_GetModeSelectMsg(void) {
    if (g_lb.bubbleMsg[0] == '\0') {
        return "Pick Public Match to race now, or play with friends!";
    }
    return g_lb.bubbleMsg;
}

void WebLobby_OnPlayAgainFromResult(void) {
    g_lb.pendingPlayAgainReturn = 1;
    g_lb.localReady = 1;
    enqueue_action(LOBBY_ACT_PLAY_AGAIN, "");
}

void WebLobby_OnLeaveFromResult(void) {
    g_lb.pendingPlayAgainReturn = 0;
    g_lb.localReady = 0;
    g_lb.netPhase = LOBBY_NET_IDLE;
    g_lb.roomCode[0] = '\0';
    enqueue_action(LOBBY_ACT_LEAVE, "");
}

/* ---- WASM <-> JS Bridge Exports ---- */

int WebLobby_PollAction(void) {
    int type;
    if (g_lb.qHead == g_lb.qTail) {
        g_lb.lastPoppedArg[0] = '\0';
        return LOBBY_ACT_NONE;
    }
    type = g_lb.queue[g_lb.qHead].type;
    copy_str_safe(g_lb.lastPoppedArg, sizeof(g_lb.lastPoppedArg), g_lb.queue[g_lb.qHead].arg);
    g_lb.qHead = (g_lb.qHead + 1) % ACT_QUEUE_CAP;
    return type;
}

const char *WebLobby_GetActionArg(void) {
    return g_lb.lastPoppedArg;
}

void WebLobby_SyncState(int netPhase, const char *roomCode, int isPrivate,
                        int isHost, int myAid, int playerCount,
                        int countdownSec, int rttMs, const char *statusMsg) {
    int prevCount = g_lb.playerCount;
    g_lb.netPhase     = netPhase;
    copy_str_safe(g_lb.roomCode, sizeof(g_lb.roomCode), roomCode ? roomCode : "");
    g_lb.isPrivate    = isPrivate ? 1 : 0;
    g_lb.isHost       = isHost ? 1 : 0;
    g_lb.myAid        = myAid;
    g_lb.playerCount  = playerCount;
    g_lb.countdownSec = countdownSec;
    g_lb.rttMs        = rttMs;
    copy_str_safe(g_lb.statusMsg, sizeof(g_lb.statusMsg), statusMsg ? statusMsg : "");

    if (myAid >= 0 && myAid < WEB_NET_MAX_PLAYERS) {
        const WebNetPlayer *me = WebNet_GetRosterSlot(myAid);
        if (me && me->present) {
            g_lb.localReady = me->ready ? 1 : 0;
        }
    }

    if (g_lb.active) {
        if (netPhase == LOBBY_NET_WAITING || netPhase == LOBBY_NET_COUNTDOWN) {
            if (g_lb.subState != LOBBY_SUB_WAITING_ROOM) {
                g_lb.subState = LOBBY_SUB_WAITING_ROOM;
                g_lb.headerDirty = 1;
            }
            if (playerCount > prevCount && prevCount > 0) {
                Audio_PlaySfx(0x27);
            }
        } else if (netPhase == LOBBY_NET_ERROR) {
            if (g_lb.subState == LOBBY_SUB_WAITING_ROOM) {
                g_lb.subState = LOBBY_SUB_MODE_SELECT;
                g_lb.headerDirty = 1;
            }
            if (g_lb.statusMsg[0] != '\0') {
                char msg[192];
                snprintf(msg, sizeof(msg), "%s\n\nPlease try again!", g_lb.statusMsg);
                set_bubble_message(msg);
            } else {
                set_bubble_message("Server offline -- check\nyour connection and\ntry again.");
            }
        }
        g_lb.dirty = 1;
    }
}

void WebLobby_NotifyCopied(void) {
    g_lb.copiedTimer = 120;
    g_lb.dirty = 1;
}

void WebLobby_SetPlayerName(const char *nameUtf8) {
    if (!nameUtf8 || !nameUtf8[0]) return;
    copy_str_safe(g_lb.playerName, sizeof(g_lb.playerName), nameUtf8);
    if (strlen(g_lb.playerName) > 10) g_lb.playerName[10] = '\0';
    WebNet_SetOwnerInfo(g_lb.playerName, 2);
    g_lb.dirty = 1;
}

void WebLobby_OpenInvite(const char *roomCode) {
    char clean[8];
    int i, n = 0;
    if (!roomCode) return;
    for (i = 0; roomCode[i] != '\0' && n < 4; i++) {
        int c = is_valid_code_char((unsigned char)roomCode[i]);
        if (c) clean[n++] = (char)c;
    }
    clean[n] = '\0';
    if (n != 4) return;

    copy_str_safe(g_lb.pendingInviteCode, sizeof(g_lb.pendingInviteCode), clean);
    g_AppMode = APP_MODE_WIRELESS;
    g_PlayMode = PLAY_MODE_VS_CALC;

    if (g_CurSceneId == SCENE_WIRELESS_VS_HOST && g_lb.active) {
        copy_str_safe(g_lb.codeBuf, sizeof(g_lb.codeBuf), clean);
        g_lb.codeLen = 4;
        g_lb.pendingInviteCode[0] = '\0';
        g_lb.subState = LOBBY_SUB_ENTER_CODE;
        g_lb.netPhase = LOBBY_NET_CONNECTING;
        g_lb.headerDirty = 1;
        g_lb.dirty = 1;
        enqueue_action(LOBBY_ACT_JOIN_PRIV, clean);
    } else {
        g_FadeMode = 0;
        g_FadeNextMode = 3;
        g_FadeTimer = 0;
        SceneMgr_ChangeScene(SCENE_WIRELESS_VS_HOST);
        g_NextSceneId = SCENE_WIRELESS_VS_HOST;
    }
}

void WebLobby_EnterWaitingRoom(int isLeftHanded) {
    uint8_t nextLeft = isLeftHanded ? 1u : 0u;
    int handedChanged = (g_IsLeftHanded != nextLeft);
    g_IsLeftHanded = nextLeft;
    g_AppMode = APP_MODE_WIRELESS;
    g_PlayMode = PLAY_MODE_VS_CALC;
    g_lb.pendingOpenAction = 0;
    g_lb.pendingPlayAgainReturn = 1;

    if (g_CurSceneId == SCENE_WIRELESS_VS_HOST && g_lb.active && !handedChanged) {
        g_lb.pendingPlayAgainReturn = 0;
        g_lb.subState = LOBBY_SUB_WAITING_ROOM;
        g_lb.headerDirty = 1;
        g_lb.dirty = 1;
    } else {
        g_FadeMode = 0;
        g_FadeNextMode = 3;
        g_FadeTimer = 0;
        SceneMgr_ChangeScene(SCENE_WIRELESS_VS_HOST);
        g_NextSceneId = SCENE_WIRELESS_VS_HOST;
    }
}

void WebLobby_OpenPrivateAction(int action, int questionCount, int isLeftHanded) {
    uint8_t nextLeft;
    int handedChanged;
    if (action != 1 && action != 2) return;
    nextLeft = isLeftHanded ? 1u : 0u;
    handedChanged = (g_IsLeftHanded != nextLeft);
    WebNet_SetVsQuestionCount(questionCount);
    g_IsLeftHanded = nextLeft;
    g_AppMode = APP_MODE_WIRELESS;
    g_PlayMode = PLAY_MODE_VS_CALC;
    g_lb.pendingPlayAgainReturn = 0;
    g_lb.pendingInviteCode[0] = '\0';

    if (g_CurSceneId == SCENE_WIRELESS_VS_HOST && g_lb.active && !handedChanged) {
        g_lb.pendingOpenAction = 0;
        if (action == 1) {
            g_lb.subState = LOBBY_SUB_MODE_SELECT;
            g_lb.netPhase = LOBBY_NET_CONNECTING;
            set_bubble_message("Creating a Private\nRoom...\nPlease wait a moment.");
            enqueue_action(LOBBY_ACT_CREATE_PRIV, active_mode_str());
        } else {
            g_lb.codeBuf[0] = '\0';
            g_lb.codeLen = 0;
            g_lb.statusMsg[0] = '\0';
            if (g_lb.netPhase == LOBBY_NET_ERROR) g_lb.netPhase = LOBBY_NET_IDLE;
            g_lb.subState = LOBBY_SUB_ENTER_CODE;
        }
        g_lb.headerDirty = 1;
        g_lb.dirty = 1;
    } else {
        g_lb.pendingOpenAction = action;
        g_FadeMode = 0;
        g_FadeNextMode = 3;
        g_FadeTimer = 0;
        SceneMgr_ChangeScene(SCENE_WIRELESS_VS_HOST);
        g_NextSceneId = SCENE_WIRELESS_VS_HOST;
    }
}

void WebLobby_MinimizeToTitle(void) {
    g_lb.pendingPlayAgainReturn = 0;
    g_lb.pendingOpenAction = 0;
    g_AppMode = APP_MODE_TITLE;
    g_PlayMode = PLAY_MODE_NONE;
    g_FadeMode = 0;
    g_FadeNextMode = 3;
    g_FadeTimer = 0;
    SceneMgr_ChangeScene(SCENE_TITLE);
    g_NextSceneId = SCENE_TITLE;
}

void WebLobby_PlayAlertSfx(int sfxId) {
    if (sfxId >= 0) {
        Audio_PlaySfx(sfxId);
    }
}

int WebLobby_WantsKeyboard(void) {
    if (!g_lb.active || g_CurSceneId != SCENE_WIRELESS_VS_HOST) return 0;
    return (g_lb.subState == LOBBY_SUB_ENTER_CODE || g_lb.subState == LOBBY_SUB_EDIT_NAME) ? 1 : 0;
}

void WebLobby_KeyInput(int keyCode) {
    if (!WebLobby_WantsKeyboard()) return;

    if (keyCode == 27) {
        Audio_PlaySfx(0);
        g_lb.subState = LOBBY_SUB_MODE_SELECT;
        g_lb.headerDirty = 1;
        g_lb.dirty = 1;
        return;
    }

    if (g_lb.subState == LOBBY_SUB_ENTER_CODE) {
        if (keyCode == 8) {
            if (g_lb.codeLen > 0) {
                g_lb.codeBuf[--g_lb.codeLen] = '\0';
                Audio_PlaySfx(0);
                g_lb.dirty = 1;
            }
        } else if (keyCode == 13) {
            if (g_lb.codeLen == 4 && g_lb.netPhase != LOBBY_NET_CONNECTING) {
                Audio_PlaySfx(0x13);
                g_lb.netPhase = LOBBY_NET_CONNECTING;
                g_lb.statusMsg[0] = '\0';
                enqueue_action(LOBBY_ACT_JOIN_PRIV, g_lb.codeBuf);
                g_lb.dirty = 1;
            }
        } else {
            int c = is_valid_code_char(keyCode);
            if (c && g_lb.codeLen < 4) {
                g_lb.codeBuf[g_lb.codeLen++] = (char)c;
                g_lb.codeBuf[g_lb.codeLen] = '\0';
                Audio_PlaySfx(0x13);
                g_lb.dirty = 1;
            }
        }
    } else if (g_lb.subState == LOBBY_SUB_EDIT_NAME) {
        if (keyCode == 8) {
            if (g_lb.editNameLen > 0) {
                g_lb.editNameBuf[--g_lb.editNameLen] = '\0';
                Audio_PlaySfx(0);
                g_lb.dirty = 1;
            }
        } else if (keyCode == 13) {
            Audio_PlaySfx(0x13);
            if (g_lb.editNameLen > 0) {
                copy_str_safe(g_lb.playerName, sizeof(g_lb.playerName), g_lb.editNameBuf);
                WebNet_SetOwnerInfo(g_lb.playerName, 2);
                enqueue_action(LOBBY_ACT_SET_NAME, g_lb.playerName);
            }
            g_lb.subState = LOBBY_SUB_MODE_SELECT;
            g_lb.headerDirty = 1;
            g_lb.dirty = 1;
        } else if (keyCode >= 0x20 && keyCode <= 0x7E) {
            if (g_lb.editNameLen < 10 && !(keyCode == ' ' && g_lb.editNameLen == 0)) {
                g_lb.editNameBuf[g_lb.editNameLen++] = (char)keyCode;
                g_lb.editNameBuf[g_lb.editNameLen] = '\0';
                Audio_PlaySfx(0x13);
                g_lb.dirty = 1;
            }
        }
    }
}

int WebLobby_GetSubState(void) {
    return g_lb.active ? g_lb.subState : -1;
}

const char *WebLobby_GetRoomCode(void) {
    return g_lb.roomCode;
}
