/* Clean-room runtime VRAM patcher & speech-bubble text for Brain Age Multiplayer.
 *
 * Operates strictly on runtime VRAM + Palette RAM after the user's BYOR ROM
 * has loaded its native graphics (File_1stSelectR_e_ch.cmp, Com_HomeR_US_ch.cmp,
 * Stay_Belt). Zero copyrighted pixels, tiles, or font tables are stored here.
 */

#include "menu_patch.h"
#include "web_ui.h"
#include "web_net.h"
#include "nds_mmio.h"
#include <stdint.h>
#include <stdio.h>
#include <string.h>

extern uint32_t FileLoader_GetUncompressedSize(const char *path);
extern void     FileLoader_ReadToBuffer(const char *path, void *dst, uint32_t sz, int a3);
extern void    *AppHeap_Alloc(uint32_t sz, int align);
extern void     AppHeap_Free(void *p);

/* ---- 4bpp 2D-mapped Sub OBJ VRAM pixel helpers (32 tiles/row = 256 px) ---- */

static inline uint8_t sub_obj_get_px(const uint8_t *vram, int vx, int vy) {
    int tx = vx >> 3;
    int ty = vy >> 3;
    int lx = vx & 7;
    int ly = vy & 7;
    int tile = ty * 32 + tx;
    uint8_t b = vram[tile * 32 + ly * 4 + (lx >> 1)];
    return (lx & 1) ? (uint8_t)(b >> 4) : (uint8_t)(b & 0x0Fu);
}

static inline void sub_obj_set_px(uint8_t *vram, int vx, int vy, uint8_t c) {
    int tx = vx >> 3;
    int ty = vy >> 3;
    int lx = vx & 7;
    int ly = vy & 7;
    int tile = ty * 32 + tx;
    uint8_t *b = &vram[tile * 32 + ly * 4 + (lx >> 1)];
    if (lx & 1) {
        *b = (uint8_t)((*b & 0x0Fu) | ((c & 0x0Fu) << 4));
    } else {
        *b = (uint8_t)((*b & 0xF0u) | (c & 0x0Fu));
    }
}

/* ---- Palette Helpers ---- */

static void rgb555_to_rgb8(uint16_t c, int *r, int *g, int *b) {
    *r = (int)((c & 31u) * 255u / 31u);
    *g = (int)(((c >> 5) & 31u) * 255u / 31u);
    *b = (int)(((c >> 10) & 31u) * 255u / 31u);
}

static uint8_t find_nearest_pal(const uint16_t *pal16, int tr, int tg, int tb) {
    int best_idx = 1;
    int best_dist = 0x7fffffff;
    int i;
    for (i = 1; i < 16; i++) {
        int r, g, b, dr, dg, db, d;
        rgb555_to_rgb8(pal16[i], &r, &g, &b);
        dr = r - tr;
        dg = g - tg;
        db = b - tb;
        d = dr * dr + dg * dg + db * db;
        if (d < best_dist) {
            best_dist = d;
            best_idx = i;
        }
    }
    return (uint8_t)best_idx;
}

/* Build an exact palette-role remap table from a source button palette (Pal 1 Red
 * or Pal 2 Blue) into Button 2's Pal 3 Green by decomposing each source color into
 * (shadow, primary, fill) barycentric weights and projecting onto Pal 3's exact
 * (shadow, primary green, mint fill) colors.
 */
static void build_pal_remap(const uint16_t *src_pal, const uint16_t *dst_pal,
                            uint8_t src_fill, uint8_t src_prim, uint8_t src_shad,
                            uint8_t dst_fill, uint8_t dst_prim, uint8_t dst_shad,
                            uint8_t out_map[16]) {
    int sf_r, sf_g, sf_b, sp_r, sp_g, sp_b, ss_r, ss_g, ss_b;
    int df_r, df_g, df_b, dp_r, dp_g, dp_b, ds_r, ds_g, ds_b;
    int i;

    rgb555_to_rgb8(src_pal[src_fill], &sf_r, &sf_g, &sf_b);
    rgb555_to_rgb8(src_pal[src_prim], &sp_r, &sp_g, &sp_b);
    rgb555_to_rgb8(src_pal[src_shad], &ss_r, &ss_g, &ss_b);

    rgb555_to_rgb8(dst_pal[dst_fill], &df_r, &df_g, &df_b);
    rgb555_to_rgb8(dst_pal[dst_prim], &dp_r, &dp_g, &dp_b);
    rgb555_to_rgb8(dst_pal[dst_shad], &ds_r, &ds_g, &ds_b);

    out_map[0] = dst_fill;
    for (i = 1; i < 16; i++) {
        int r, g, b;
        int best_u = 0, best_v = 0, best_err = 0x7fffffff;
        int u, v;
        if (i == (int)src_fill) { out_map[i] = dst_fill; continue; }
        if (i == (int)src_prim) { out_map[i] = dst_prim; continue; }
        if (i == (int)src_shad) { out_map[i] = dst_shad; continue; }

        rgb555_to_rgb8(src_pal[i], &r, &g, &b);
        /* Fit c ~= (1-u-v)*fill + u*primary + v*shadow on a 16-step simplex */
        for (u = 0; u <= 16; u++) {
            for (v = 0; v <= 16 - u; v++) {
                int w = 16 - u - v;
                int er = (w * sf_r + u * sp_r + v * ss_r) / 16 - r;
                int eg = (w * sf_g + u * sp_g + v * ss_g) / 16 - g;
                int eb = (w * sf_b + u * sp_b + v * ss_b) / 16 - b;
                int err = er * er + eg * eg + eb * eb;
                if (err < best_err) {
                    best_err = err;
                    best_u = u;
                    best_v = v;
                }
            }
        }
        {
            int w = 16 - best_u - best_v;
            int tr = (w * df_r + best_u * dp_r + best_v * ds_r) / 16;
            int tg = (w * df_g + best_u * dp_g + best_v * ds_g) / 16;
            int tb = (w * df_b + best_u * dp_b + best_v * ds_b) / 16;
            out_map[i] = find_nearest_pal(dst_pal, tr, tg, tb);
        }
    }
}

/* ---- Clean-Room 2x Supersampled Serif Canvas (for M, t, p, e & header belt) ---- */

#define SS_W 640
#define SS_H 64
static uint8_t g_ss_buf[SS_W * SS_H];

static void ss_rect(int x0, int y0, int x1, int y1) {
    int x, y;
    if (x0 < 0) x0 = 0;
    if (y0 < 0) y0 = 0;
    if (x1 > SS_W) x1 = SS_W;
    if (y1 > SS_H) y1 = SS_H;
    for (y = y0; y < y1; y++) {
        uint8_t *row = &g_ss_buf[y * SS_W];
        for (x = x0; x < x1; x++) row[x] = 1;
    }
}

static void ss_clear_rect(int x0, int y0, int x1, int y1) {
    int x, y;
    if (x0 < 0) x0 = 0;
    if (y0 < 0) y0 = 0;
    if (x1 > SS_W) x1 = SS_W;
    if (y1 > SS_H) y1 = SS_H;
    for (y = y0; y < y1; y++) {
        uint8_t *row = &g_ss_buf[y * SS_W];
        for (x = x0; x < x1; x++) row[x] = 0;
    }
}

static void ss_disc(int cx, int cy, int rx, int ry, uint8_t val) {
    int x, y;
    int rx2 = rx * rx, ry2 = ry * ry, lim = rx2 * ry2;
    for (y = cy - ry; y <= cy + ry; y++) {
        if (y < 0 || y >= SS_H) continue;
        int dy = y - cy, dy2 = dy * dy;
        for (x = cx - rx; x <= cx + rx; x++) {
            if (x < 0 || x >= SS_W) continue;
            int dx = x - cx;
            if (dx * dx * ry2 + dy2 * rx2 <= lim) g_ss_buf[y * SS_W + x] = val;
        }
    }
}

static void ss_ring(int cx, int cy, int orx, int ory, int irx, int iry,
                    int x_min, int x_max, int y_min, int y_max) {
    int x, y;
    int orx2 = orx * orx, ory2 = ory * ory, olim = orx2 * ory2;
    int irx2 = irx * irx, iry2 = iry * iry, ilim = irx2 * iry2;
    for (y = y_min; y < y_max; y++) {
        if (y < 0 || y >= SS_H) continue;
        int dy = y - cy, dy2 = dy * dy;
        for (x = x_min; x < x_max; x++) {
            if (x < 0 || x >= SS_W) continue;
            int dx = x - cx, dx2 = dx * dx;
            if (dx2 * ory2 + dy2 * orx2 <= olim && dx2 * iry2 + dy2 * irx2 >= ilim) {
                g_ss_buf[y * SS_W + x] = 1;
            }
        }
    }
}

static void ss_diag_w(int x0, int y0, int x1, int y1, int left_w, int right_w) {
    int y;
    int dy = y1 - y0;
    if (dy == 0) return;
    int ya = (y0 < y1) ? y0 : y1;
    int yb = (y0 < y1) ? y1 : y0;
    for (y = ya; y <= yb; y++) {
        if (y < 0 || y >= SS_H) continue;
        int cx = x0 + ((x1 - x0) * (y - y0)) / dy;
        ss_rect(cx - left_w, y, cx + right_w + 1, y + 1);
    }
}

/* Draw a crisp serif glyph in 2x supersampled coordinates matching Daily Training's
 * exact proportions (cap=22px=44ss, x-height=15px=30ss, desc=5px=10ss, stem=3.5px=7ss).
 * Coordinates: CAP=2, XH=16, BL=46, DESC=56. Returns 2x advance width.
 */
static int ss_draw_serif_glyph(int x, char ch) {
    const int CAP = 2;
    const int XH  = 16;
    const int BL  = 46;
    const int ST  = 7; /* 3.5px bold vertical stem matching Daily Training */

    switch (ch) {
    case 'M':
        /* Classic tapered serif M matching Daily Training / Quick Play proportions:
         * slim left hairline stem (5ss), bold right stem (7ss), crisp V vertex, bracketed serifs */
        ss_rect(x + 5, CAP + 1, x + 10, BL - 1);
        ss_rect(x + 34, CAP + 1, x + 41, BL - 1);
        /* Top & bottom bracketed serifs */
        ss_rect(x + 1, CAP, x + 13, CAP + 3);
        ss_rect(x + 1, BL - 3, x + 13, BL);
        ss_rect(x + 32, CAP, x + 45, CAP + 3);
        ss_rect(x + 31, BL - 3, x + 45, BL);
        /* Subtle serif brackets */
        ss_rect(x + 3, CAP + 2, x + 11, CAP + 4);
        ss_rect(x + 3, BL - 4, x + 11, BL - 2);
        ss_rect(x + 33, CAP + 2, x + 43, CAP + 4);
        ss_rect(x + 33, BL - 4, x + 43, BL - 2);
        /* Tapered V diagonals meeting cleanly at baseline apex */
        ss_diag_w(x + 10, CAP + 2, x + 22, BL - 2, 3, 2);
        ss_diag_w(x + 35, CAP + 2, x + 23, BL - 2, 1, 2);
        ss_rect(x + 21, BL - 3, x + 25, BL);
        return 46;

    case 'P':
        ss_rect(x + 4, CAP, x + 4 + ST, BL);
        ss_rect(x + 1, CAP, x + 15, CAP + 3);
        ss_rect(x + 1, BL - 3, x + 15, BL);
        ss_ring(x + 16, CAP + 12, 13, 12, 7, 8, x + 8, x + 30, CAP, CAP + 25);
        ss_rect(x + 8, CAP, x + 18, CAP + 4);
        ss_rect(x + 8, CAP + 21, x + 18, CAP + 25);
        return 30;

    case 'R':
        ss_rect(x + 4, CAP, x + 4 + ST, BL);
        ss_rect(x + 1, CAP, x + 15, CAP + 3);
        ss_rect(x + 1, BL - 3, x + 15, BL);
        ss_ring(x + 16, CAP + 12, 13, 12, 7, 8, x + 8, x + 30, CAP, CAP + 25);
        ss_rect(x + 8, CAP, x + 18, CAP + 4);
        ss_rect(x + 8, CAP + 21, x + 18, CAP + 25);
        ss_diag_w(x + 18, CAP + 23, x + 27, BL - 1, 3, 3);
        ss_rect(x + 24, BL - 3, x + 33, BL);
        return 33;

    case 'C':
        ss_ring(x + 17, (CAP + BL) / 2, 15, 22, 8, 17, x + 2, x + 32, CAP, BL + 1);
        ss_clear_rect(x + 22, CAP + 10, x + 34, BL - 9);
        ss_rect(x + 25, CAP + 2, x + 30, CAP + 11);
        return 32;

    case 'J':
        ss_rect(x + 11, CAP, x + 11 + ST, BL - 7);
        ss_rect(x + 7, CAP, x + 22, CAP + 3);
        ss_ring(x + 10, BL - 8, 9, 8, 4, 4, x + 1, x + 19, BL - 9, BL + 1);
        ss_disc(x + 4, BL - 6, 3, 3, 1);
        return 23;

    case 'O':
        ss_ring(x + 17, (CAP + BL) / 2, 15, 22, 8, 17, x + 2, x + 33, CAP, BL + 1);
        return 34;

    case 'Q':
        ss_ring(x + 17, (CAP + BL) / 2, 15, 22, 8, 17, x + 2, x + 33, CAP, BL + 1);
        ss_diag_w(x + 18, BL - 10, x + 31, BL + 4, 3, 2);
        return 34;

    case 'A':
        ss_diag_w(x + 16, CAP + 1, x + 5, BL - 1, 2, 3);
        ss_diag_w(x + 16, CAP + 1, x + 27, BL - 1, 3, 3);
        ss_rect(x + 9, XH + 15, x + 24, XH + 19);
        ss_rect(x + 1, BL - 3, x + 12, BL);
        ss_rect(x + 21, BL - 3, x + 32, BL);
        return 33;

    case 'B':
        ss_rect(x + 4, CAP, x + 4 + ST, BL);
        ss_rect(x + 1, CAP, x + 15, CAP + 3);
        ss_rect(x + 1, BL - 3, x + 16, BL);
        ss_ring(x + 15, CAP + 11, 12, 11, 6, 7, x + 8, x + 28, CAP, CAP + 23);
        ss_ring(x + 16, BL - 12, 13, 12, 7, 8, x + 8, x + 30, BL - 24, BL + 1);
        return 30;

    case 'D':
        ss_rect(x + 4, CAP, x + 4 + ST, BL);
        ss_rect(x + 1, CAP, x + 15, CAP + 3);
        ss_rect(x + 1, BL - 3, x + 15, BL);
        ss_ring(x + 14, (CAP + BL) / 2, 16, 22, 9, 17, x + 8, x + 31, CAP, BL + 1);
        return 32;

    case 'E':
        ss_rect(x + 4, CAP, x + 4 + ST, BL);
        ss_rect(x + 1, CAP, x + 26, CAP + 4);
        ss_rect(x + 8, (CAP + BL) / 2 - 2, x + 23, (CAP + BL) / 2 + 2);
        ss_rect(x + 1, BL - 4, x + 27, BL);
        ss_rect(x + 23, CAP, x + 26, CAP + 8);
        ss_rect(x + 24, BL - 8, x + 27, BL);
        return 29;

    case 'F':
        ss_rect(x + 4, CAP, x + 4 + ST, BL);
        ss_rect(x + 1, CAP, x + 25, CAP + 4);
        ss_rect(x + 8, (CAP + BL) / 2 - 2, x + 22, (CAP + BL) / 2 + 2);
        ss_rect(x + 1, BL - 3, x + 14, BL);
        return 27;

    case 'G':
        ss_ring(x + 17, (CAP + BL) / 2, 15, 22, 8, 17, x + 2, x + 32, CAP, BL + 1);
        ss_clear_rect(x + 22, CAP + 9, x + 34, BL - 15);
        ss_rect(x + 18, (CAP + BL) / 2 + 1, x + 32, (CAP + BL) / 2 + 5);
        ss_rect(x + 24, (CAP + BL) / 2 + 2, x + 30, BL - 2);
        return 33;

    case 'H':
        ss_rect(x + 4, CAP, x + 4 + ST, BL);
        ss_rect(x + 23, CAP, x + 23 + ST, BL);
        ss_rect(x + 8, (CAP + BL) / 2 - 2, x + 25, (CAP + BL) / 2 + 2);
        ss_rect(x + 1, CAP, x + 14, CAP + 3);
        ss_rect(x + 1, BL - 3, x + 14, BL);
        ss_rect(x + 20, CAP, x + 33, CAP + 3);
        ss_rect(x + 20, BL - 3, x + 33, BL);
        return 34;

    case 'K':
        ss_rect(x + 4, CAP, x + 4 + ST, BL);
        ss_rect(x + 1, CAP, x + 14, CAP + 3);
        ss_rect(x + 1, BL - 3, x + 14, BL);
        ss_diag_w(x + 26, CAP + 2, x + 10, (CAP + BL) / 2 + 2, 2, 3);
        ss_diag_w(x + 13, (CAP + BL) / 2 - 2, x + 27, BL - 1, 3, 3);
        ss_rect(x + 22, BL - 3, x + 32, BL);
        return 33;

    case 'L':
        ss_rect(x + 4, CAP, x + 4 + ST, BL);
        ss_rect(x + 1, CAP, x + 14, CAP + 3);
        ss_rect(x + 1, BL - 4, x + 26, BL);
        ss_rect(x + 23, BL - 9, x + 26, BL);
        return 28;

    case 'N':
        ss_rect(x + 4, CAP, x + 4 + 6, BL);
        ss_rect(x + 24, CAP, x + 24 + 6, BL);
        ss_diag_w(x + 8, CAP + 2, x + 26, BL - 2, 3, 3);
        ss_rect(x + 1, CAP, x + 12, CAP + 3);
        ss_rect(x + 1, BL - 3, x + 12, BL);
        ss_rect(x + 21, CAP, x + 32, CAP + 3);
        return 33;

    case 'S':
        ss_ring(x + 13, CAP + 11, 11, 11, 5, 7, x + 2, x + 24, CAP, CAP + 22);
        ss_clear_rect(x + 13, CAP + 10, x + 26, CAP + 22);
        ss_ring(x + 13, BL - 12, 12, 12, 6, 8, x + 1, x + 25, BL - 24, BL + 1);
        ss_clear_rect(x + 0, BL - 24, x + 12, BL - 10);
        ss_diag_w(x + 6, CAP + 16, x + 20, BL - 17, 3, 3);
        return 26;

    case 'T':
        ss_rect(x + 12, CAP, x + 12 + ST, BL);
        ss_rect(x + 1, CAP, x + 30, CAP + 4);
        ss_rect(x + 1, CAP, x + 4, CAP + 9);
        ss_rect(x + 27, CAP, x + 30, CAP + 9);
        ss_rect(x + 8, BL - 3, x + 23, BL);
        return 31;

    case 'U':
        ss_rect(x + 4, CAP, x + 4 + ST, BL - 11);
        ss_rect(x + 23, CAP, x + 23 + ST, BL - 11);
        ss_ring(x + 17, BL - 12, 13, 12, 6, 8, x + 4, x + 30, BL - 13, BL + 1);
        ss_rect(x + 1, CAP, x + 14, CAP + 3);
        ss_rect(x + 20, CAP, x + 33, CAP + 3);
        return 34;

    case 'V':
        ss_diag_w(x + 5, CAP + 1, x + 16, BL - 1, 3, 3);
        ss_diag_w(x + 27, CAP + 1, x + 16, BL - 1, 2, 3);
        ss_rect(x + 1, CAP, x + 12, CAP + 3);
        ss_rect(x + 21, CAP, x + 31, CAP + 3);
        return 32;

    case 'W':
        ss_diag_w(x + 4, CAP + 1, x + 12, BL - 1, 3, 2);
        ss_diag_w(x + 20, CAP + 5, x + 12, BL - 1, 2, 2);
        ss_diag_w(x + 20, CAP + 5, x + 28, BL - 1, 2, 3);
        ss_diag_w(x + 36, CAP + 1, x + 28, BL - 1, 2, 2);
        ss_rect(x + 1, CAP, x + 10, CAP + 3);
        ss_rect(x + 30, CAP, x + 40, CAP + 3);
        return 41;

    case 'X':
        ss_diag_w(x + 5, CAP + 1, x + 25, BL - 1, 3, 3);
        ss_diag_w(x + 25, CAP + 1, x + 5, BL - 1, 2, 3);
        ss_rect(x + 1, CAP, x + 12, CAP + 3);
        ss_rect(x + 19, CAP, x + 29, CAP + 3);
        ss_rect(x + 1, BL - 3, x + 12, BL);
        ss_rect(x + 19, BL - 3, x + 29, BL);
        return 30;

    case 'Y':
        ss_diag_w(x + 5, CAP + 1, x + 15, (CAP + BL) / 2 + 2, 3, 3);
        ss_diag_w(x + 25, CAP + 1, x + 15, (CAP + BL) / 2 + 2, 2, 3);
        ss_rect(x + 12, (CAP + BL) / 2, x + 12 + ST, BL);
        ss_rect(x + 1, CAP, x + 12, CAP + 3);
        ss_rect(x + 19, CAP, x + 29, CAP + 3);
        ss_rect(x + 8, BL - 3, x + 22, BL);
        return 30;

    case 'Z':
        ss_rect(x + 2, CAP, x + 26, CAP + 4);
        ss_diag_w(x + 23, CAP + 3, x + 5, BL - 3, 3, 3);
        ss_rect(x + 2, BL - 4, x + 27, BL);
        return 28;

    case 'u':
        ss_rect(x + 3, XH, x + 3 + ST, BL - 9);
        ss_rect(x + 19, XH, x + 19 + ST, BL);
        ss_rect(x + 1, XH, x + 3 + ST, XH + 3);
        ss_rect(x + 17, XH, x + 19 + ST, XH + 3);
        ss_rect(x + 19, BL - 3, x + 28, BL);
        ss_ring(x + 13, BL - 10, 10, 10, 4, 5, x + 3, x + 23, BL - 11, BL + 1);
        return 29;

    case 'l':
        ss_rect(x + 3, CAP, x + 3 + ST, BL);
        ss_rect(x + 1, CAP, x + 3 + ST, CAP + 3);
        ss_rect(x + 1, BL - 3, x + 12, BL);
        return 13;

    case 't':
        /* Sleek serif 't': tapered ascender + bold vertical stem + crisp crossbar + curved tail */
        ss_rect(x + 6, CAP + 7, x + 6 + 6, BL - 6);
        ss_diag_w(x + 10, CAP + 4, x + 8, CAP + 9, 1, 2);
        ss_rect(x + 2, XH + 1, x + 17, XH + 4);
        ss_ring(x + 12, BL - 6, 6, 6, 2, 3, x + 6, x + 18, BL - 6, BL + 1);
        ss_rect(x + 12, BL - 4, x + 18, BL - 1);
        return 19;

    case 'i':
        ss_disc(x + 6, CAP + 5, 3, 3, 1);
        ss_rect(x + 3, XH, x + 3 + ST, BL);
        ss_rect(x + 1, XH, x + 3 + ST, XH + 3);
        ss_rect(x + 1, BL - 3, x + 12, BL);
        return 13;

    case 'p':
        /* Sleek Times serif 'p': clean stem, open balanced bowl, matching x-height & descender */
        ss_rect(x + 4, XH + 1, x + 4 + 6, BL + 9);
        ss_rect(x + 1, XH + 1, x + 10, XH + 4);
        ss_rect(x + 1, BL + 7, x + 13, BL + 10);
        ss_ring(x + 16, (XH + 2 + BL) / 2, 12, 14, 7, 10, x + 8, x + 28, XH + 1, BL + 1);
        return 29;

    case 'a':
        ss_ring(x + 12, XH + 10, 11, 10, 5, 6, x + 2, x + 23, XH, XH + 11);
        ss_rect(x + 17, XH + 8, x + 17 + ST, BL);
        ss_rect(x + 17, BL - 3, x + 26, BL);
        ss_ring(x + 11, BL - 9, 10, 9, 4, 5, x + 1, x + 20, BL - 18, BL + 1);
        return 27;

    case 'y':
        ss_diag_w(x + 5, XH + 1, x + 14, BL - 1, 3, 3);
        ss_diag_w(x + 23, XH + 1, x + 11, BL + 10, 2, 2);
        ss_rect(x + 1, XH, x + 11, XH + 3);
        ss_rect(x + 19, XH, x + 28, XH + 3);
        ss_disc(x + 8, BL + 9, 3, 3, 1);
        return 29;

    case 'e':
        /* Classic serif 'e' raised to full x-height (XH..BL) with balanced 6ss walls
         * so its height, stroke weight, and green contrast match 'a', 'y', and 'r' evenly */
        ss_ring(x + 13, (XH + BL) / 2, 12, 15, 6, 9, x + 1, x + 25, XH, BL + 1);
        ss_clear_rect(x + 14, XH + 17, x + 26, BL - 5);
        ss_rect(x + 3, XH + 13, x + 24, XH + 17);
        ss_rect(x + 13, BL - 5, x + 24, BL);
        return 26;

    case 'r':
        ss_rect(x + 3, XH, x + 3 + ST, BL);
        ss_rect(x + 1, XH, x + 3 + ST, XH + 3);
        ss_rect(x + 1, BL - 3, x + 13, BL);
        ss_ring(x + 14, XH + 9, 9, 9, 4, 5, x + 8, x + 22, XH, XH + 9);
        ss_disc(x + 19, XH + 4, 3, 3, 1);
        return 22;

    case 'b':
        ss_rect(x + 3, CAP, x + 3 + ST, BL);
        ss_rect(x + 1, CAP, x + 3 + ST, CAP + 3);
        ss_ring(x + 15, (XH + BL) / 2, 13, 15, 6, 10, x + 7, x + 29, XH, BL + 1);
        return 30;

    case 'c':
        ss_ring(x + 14, (XH + BL) / 2, 13, 15, 6, 10, x + 1, x + 27, XH, BL + 1);
        ss_clear_rect(x + 16, XH + 8, x + 28, BL - 7);
        ss_disc(x + 22, XH + 6, 3, 3, 1);
        return 26;

    case 'd':
        ss_rect(x + 18, CAP, x + 18 + ST, BL);
        ss_rect(x + 16, CAP, x + 18 + ST, CAP + 3);
        ss_rect(x + 18, BL - 3, x + 28, BL);
        ss_ring(x + 13, (XH + BL) / 2, 12, 15, 6, 10, x + 1, x + 21, XH, BL + 1);
        return 29;

    case 'h':
        ss_rect(x + 3, CAP, x + 3 + ST, BL);
        ss_rect(x + 1, CAP, x + 3 + ST, CAP + 3);
        ss_rect(x + 1, BL - 3, x + 12, BL);
        ss_rect(x + 18, XH + 8, x + 18 + ST, BL);
        ss_rect(x + 16, BL - 3, x + 27, BL);
        ss_ring(x + 14, XH + 10, 10, 10, 4, 5, x + 7, x + 25, XH, XH + 10);
        return 28;

    case 'm':
        ss_rect(x + 3, XH, x + 3 + 6, BL);
        ss_rect(x + 16, XH + 7, x + 16 + 6, BL);
        ss_rect(x + 29, XH + 7, x + 29 + 6, BL);
        ss_ring(x + 12, XH + 9, 9, 9, 4, 5, x + 6, x + 22, XH, XH + 9);
        ss_ring(x + 25, XH + 9, 9, 9, 4, 5, x + 19, x + 35, XH, XH + 9);
        ss_rect(x + 1, XH, x + 9, XH + 3);
        ss_rect(x + 1, BL - 3, x + 11, BL);
        ss_rect(x + 14, BL - 3, x + 24, BL);
        ss_rect(x + 27, BL - 3, x + 37, BL);
        return 38;

    case 'n':
        ss_rect(x + 3, XH, x + 3 + ST, BL);
        ss_rect(x + 1, XH, x + 3 + ST, XH + 3);
        ss_rect(x + 1, BL - 3, x + 12, BL);
        ss_rect(x + 18, XH + 8, x + 18 + ST, BL);
        ss_rect(x + 16, BL - 3, x + 27, BL);
        ss_ring(x + 14, XH + 10, 10, 10, 4, 5, x + 7, x + 25, XH, XH + 10);
        return 28;

    case 'o':
        ss_ring(x + 14, (XH + BL) / 2, 13, 15, 6, 10, x + 1, x + 27, XH, BL + 1);
        return 28;

    case 's':
        ss_ring(x + 11, XH + 8, 9, 8, 4, 4, x + 2, x + 20, XH, XH + 16);
        ss_clear_rect(x + 11, XH + 8, x + 22, XH + 16);
        ss_ring(x + 11, BL - 8, 10, 8, 4, 4, x + 1, x + 21, BL - 16, BL + 1);
        ss_clear_rect(x + 0, BL - 16, x + 10, BL - 7);
        ss_diag_w(x + 5, XH + 11, x + 17, BL - 11, 3, 2);
        return 22;

    case ':':
        ss_disc(x + 5, XH + 7, 3, 3, 1);
        ss_disc(x + 5, BL - 4, 3, 3, 1);
        return 11;

    case '*':
        /* Crisp multiplication sign '×' matching Calculation Battle x30 */
        ss_diag_w(x + 3, XH + 3, x + 21, BL - 5, 2, 2);
        ss_diag_w(x + 21, XH + 3, x + 3, BL - 5, 2, 2);
        return 25;

    case ' ':
        return 12;

    default:
        /* Digits 2..9 for room codes in header belt */
        if (ch >= '0' && ch <= '9') {
            int cx = x + 12;
            switch (ch) {
            case '0': ss_ring(cx, (CAP + BL) / 2, 11, 21, 5, 16, x + 1, x + 23, CAP, BL + 1); return 25;
            case '1': ss_rect(x + 9, CAP, x + 16, BL); ss_rect(x + 5, CAP + 2, x + 11, CAP + 6); ss_rect(x + 4, BL - 3, x + 21, BL); return 24;
            case '2': ss_ring(cx, CAP + 11, 10, 11, 5, 7, x + 2, x + 22, CAP, CAP + 18); ss_diag_w(x + 19, CAP + 15, x + 4, BL - 3, 3, 3); ss_rect(x + 2, BL - 4, x + 23, BL); return 25;
            case '3': ss_ring(cx, CAP + 11, 10, 11, 5, 7, x + 2, x + 22, CAP, CAP + 22); ss_clear_rect(x + 1, CAP + 9, x + 11, CAP + 21); ss_ring(cx, BL - 11, 11, 11, 5, 7, x + 1, x + 23, BL - 22, BL + 1); ss_clear_rect(x + 1, BL - 21, x + 11, BL - 9); return 25;
            case '4': ss_rect(x + 14, CAP, x + 20, BL); ss_diag_w(x + 16, CAP + 2, x + 3, BL - 12, 3, 2); ss_rect(x + 2, BL - 14, x + 23, BL - 10); return 25;
            case '5':
                ss_rect(x + 4, CAP, x + 23, CAP + 6);
                ss_rect(x + 4, CAP, x + 10, CAP + 21);
                ss_ring(cx, BL - 13, 12, 13, 5, 8, x + 2, x + 24, BL - 26, BL + 1);
                ss_clear_rect(x + 1, BL - 24, x + 7, BL - 11);
                ss_disc(x + 6, BL - 6, 4, 4, 1);
                return 26;
            case '6': ss_ring(cx, BL - 12, 11, 12, 5, 8, x + 1, x + 23, BL - 24, BL + 1); ss_ring(cx + 2, (CAP + BL) / 2, 12, 22, 6, 17, x + 1, x + 22, CAP, BL - 10); ss_clear_rect(x + 12, CAP + 8, x + 24, BL - 18); return 25;
            case '7': ss_rect(x + 2, CAP, x + 23, CAP + 4); ss_diag_w(x + 20, CAP + 3, x + 9, BL - 1, 3, 3); return 25;
            case '8': ss_ring(cx, CAP + 11, 10, 11, 5, 7, x + 2, x + 22, CAP, CAP + 22); ss_ring(cx, BL - 11, 11, 11, 5, 7, x + 1, x + 23, BL - 22, BL + 1); return 25;
            case '9': ss_ring(cx, CAP + 12, 11, 12, 5, 8, x + 1, x + 23, CAP, CAP + 24); ss_ring(cx - 2, (CAP + BL) / 2, 12, 22, 6, 17, x + 2, x + 23, CAP + 10, BL + 1); ss_clear_rect(x + 0, CAP + 18, x + 12, BL - 8); return 25;
            }
        }
        return 12;
    }
}

/* ---- Runtime Com_HomeR_US_ch.cmp Slicer (100% Clean-Room, Loaded from User's BYOR ROM) ---- */

static const char *const kComHomeChPath = "/data/Menu/Communication/Com_HomeR_US_ch.cmp";
static const char *const kComHomePlPath = "/data/Menu/Communication/Communication_pl.bin";

/* Read a 4bpp pixel from decompressed Com_HomeR_US_ch.cmp in portrait coordinates
 * (px in [8..199], py in [38..101]) matching the 3 contiguous 64x64 OAM sprites
 * at tiles (0,5), (8,5), (16,5). */
static inline uint8_t com_home_get_px(const uint8_t *ch, int px, int py) {
    int off = px - 8;
    int chunk = off >> 6;
    int ly = off & 63;
    int lx = 101 - py;
    if (chunk < 0 || chunk > 2 || lx < 0 || lx >= 64) return 0;
    return sub_obj_get_px(ch, chunk * 64 + lx, 40 + ly);
}

static int load_com_home_transient(uint8_t **outCh, uint16_t outPal1[16]) {
    uint32_t chSz = (FileLoader_GetUncompressedSize(kComHomeChPath) + 3u) & ~3u;
    uint32_t plSz = (FileLoader_GetUncompressedSize(kComHomePlPath) + 3u) & ~3u;
    uint8_t *chBuf;
    uint16_t *plBuf;
    if (chSz == 0u || chSz > 0x20000u || plSz < 64u || plSz > 0x2000u) return 0;
    chBuf = (uint8_t *)AppHeap_Alloc(chSz, 0);
    plBuf = (uint16_t *)AppHeap_Alloc(plSz, 0);
    if (!chBuf || !plBuf) {
        if (chBuf) AppHeap_Free(chBuf);
        if (plBuf) AppHeap_Free(plBuf);
        return 0;
    }
    FileLoader_ReadToBuffer(kComHomeChPath, chBuf, chSz, 0);
    FileLoader_ReadToBuffer(kComHomePlPath, plBuf, plSz, 0);
    memcpy(outPal1, &plBuf[16], 32);
    AppHeap_Free(plBuf);
    *outCh = chBuf;
    return 1;
}

/* ---- Task 1A: 100% ROM-Sliced "Calc. Battle" on SCENE_TITLE (0x03) Button 2 ---- */

static void blit_com_slice_to_title_btn2(uint8_t *vram, const uint8_t *ch,
                                         const uint8_t map_com_to_p3[16], uint8_t fill_idx,
                                         int src_x0, int src_x1, int src_y0, int src_y1,
                                         int src_base_y, int dst_vy0, int dst_base_vx,
                                         int mask_c_u_tip) {
    int spx, spy;
    for (spx = src_x0; spx <= src_x1; spx++) {
        int dvy = dst_vy0 + (spx - src_x0);
        if (dvy < 14 || dvy > 185) continue;
        for (spy = src_y0; spy <= src_y1; spy++) {
            int dvx, sc, dc;
            if (mask_c_u_tip && spx == src_x1 && spy <= 53) continue;
            dvx = dst_base_vx + (src_base_y - spy);
            if (dvx < 19 || dvx > 51) continue;
            sc = com_home_get_px(ch, spx, spy);
            if (sc == 0 || sc == 15) continue;
            dc = map_com_to_p3[sc];
            if (dc != fill_idx) {
                uint8_t cur = sub_obj_get_px(vram, dvx, dvy);
                if (cur == fill_idx || dc < cur) {
                    sub_obj_set_px(vram, dvx, dvy, dc);
                }
            }
        }
    }
}

void MenuPatch_PatchDownloadToMultiplayer(void) {
    uint8_t *vram = &g_nds_vram[NDS_VRAM_SUB_OBJ_OFF];
    const uint16_t *pal3 = (const uint16_t *)&g_nds_pal[0x600 + 3 * 32];
    uint8_t *com_ch = 0;
    uint16_t com_pal1[16];
    uint8_t map_com_to_p3[16];
    uint8_t fill_idx, prim_idx, shad_idx;
    int vx, vy;

    /* 1. Verify button 2 interior fill is loaded */
    fill_idx = sub_obj_get_px(vram, 50, 96);
    if (fill_idx == 0) return;

    /* 2. Load Com_HomeR_US_ch.cmp & Communication_pl.bin transiently from user's ROM */
    if (!load_com_home_transient(&com_ch, com_pal1)) return;

    /* 3. Build exact palette remap from Com_HomeR_US Pal 1 (15=white, 4=green, 2=shadow)
     *    into SCENE_TITLE Button 2 Pal 3 (fill=mint, prim=green, shad=shadow) */
    prim_idx = find_nearest_pal(pal3, 0, 156, 57);
    shad_idx = find_nearest_pal(pal3, 45, 65, 57);
    build_pal_remap(com_pal1, pal3, 15, 4, 2, fill_idx, prim_idx, shad_idx, map_com_to_p3);

    /* 4. Clear button 2 interior (vy 13..186, vx 19..51), preserving rounded borders */
    for (vy = 13; vy <= 186; vy++) {
        for (vx = 19; vx <= 51; vx++) {
            sub_obj_set_px(vram, vx, vy, fill_idx);
        }
    }

    /* 5. Blit 1:1 authentic ROM-sliced "Calc. Battle" (exact 22px cap height = 0 blur!):
     *    - "Calc"   (px 22..78, w=57, baseline py=66)
     *    - "."      (i-dot px 129..135, w=7, py 44..49 placed cleanly on baseline)
     *    - space    (7px)
     *    - "Battle" (px 27..102, w=76, baseline py=92)
     *    Total width = 147px centered at vy = 102 (vy 29..175 inside 14..185). */
    {
        const int dst_base_vx = 26;
        const int start_vy = 102 - 147 / 2; /* 29 */
        blit_com_slice_to_title_btn2(vram, com_ch, map_com_to_p3, fill_idx,
                                     22, 78, 45, 67, 66, start_vy, dst_base_vx, 1);
        blit_com_slice_to_title_btn2(vram, com_ch, map_com_to_p3, fill_idx,
                                     129, 135, 44, 49, 49, start_vy + 57, dst_base_vx, 0);
        blit_com_slice_to_title_btn2(vram, com_ch, map_com_to_p3, fill_idx,
                                     27, 102, 71, 93, 92, start_vy + 57 + 7 + 7, dst_base_vx, 0);
    }

    AppHeap_Free(com_ch);
}

/* ---- Task 1B: Main BG2 Header Belt Text Patcher (ROM-Sliced "Calc. Battle" + Lobby Headers) ---- */

static inline void main_header_set_px(uint8_t *bg_chr, int px, int py, uint8_t c) {
    /* Portrait px in [0..191] -> ty = px>>3, ly = px&7
     * Portrait py in [0..31]  -> dsx = 255 - py -> tx = dsx>>3 (28..31), lx = dsx&7
     * MenuBg_LoadHeaderBelt tile layout: tile = ty * 4 + (tx - 28)
     */
    int ty = px >> 3;
    int ly = px & 7;
    int dsx = 255 - py;
    int tx = dsx >> 3;
    int lx = dsx & 7;
    int tile = ty * 4 + (tx - 28);
    uint8_t *b = &bg_chr[tile * 32 + ly * 4 + (lx >> 1)];
    if (lx & 1) {
        *b = (uint8_t)((*b & 0x0Fu) | ((c & 0x0Fu) << 4));
    } else {
        *b = (uint8_t)((*b & 0xF0u) | (c & 0x0Fu));
    }
}

extern uint8_t g_IsLeftHanded;

static void set_header_belt_palette(uint8_t palSlot) {
    uint16_t bg2cnt = NDS_REG16(0x0400000Cu);
    uint32_t scr_off = (uint32_t)((bg2cnt >> 8) & 0x1Fu) * 0x800u;
    uint16_t *bg_scr = (uint16_t *)&g_nds_vram[NDS_VRAM_MAIN_BG_OFF + scr_off];
    int txStart = g_IsLeftHanded ? 0 : 28;
    int txEnd   = txStart + 4;
    int tyStart = g_IsLeftHanded ? 8 : 0;
    int tyEnd   = tyStart + 24;
    int ty, tx;
    for (ty = tyStart; ty < tyEnd; ty++) {
        for (tx = txStart; tx < txEnd; tx++) {
            uint16_t e = bg_scr[ty * 32 + tx];
            bg_scr[ty * 32 + tx] = (uint16_t)((e & 0x0FFFu) | ((uint16_t)(palSlot & 0x0Fu) << 12));
        }
    }
}

static inline uint16_t hdr_rgb555(int r, int g, int b) {
    if (r < 0) r = 0;
    if (r > 255) r = 255;
    if (g < 0) g = 0;
    if (g > 255) g = 255;
    if (b < 0) b = 0;
    if (b > 255) b = 255;
    return (uint16_t)(((r >> 3) & 31) | (((g >> 3) & 31) << 5) | (((b >> 3) & 31) << 10));
}

static int patch_header_belt_calc_battle(uint8_t *bg_chr) {
    /* Blit 1:1 native-scale ROM-sliced "Calc. Battle" (147x23) onto Main BG2 using
     * dedicated MainBG Pal 13 smoothly blended from Communication_pl.bin Pal 1 onto
     * the exact mint header background RGB (189,255,230) so all 16 AA/shadow levels
     * stay silky-smooth with ZERO patchy quantization specks! */
    const uint16_t *pal12 = (const uint16_t *)&g_nds_pal[12 * 32];
    uint16_t *pal13 = (uint16_t *)&g_nds_pal[13 * 32];
    uint8_t *com_ch = 0;
    uint16_t com_pal1[16];
    int mr, mg, mb, i, px, py, spx, spy;

    if (!load_com_home_transient(&com_ch, com_pal1)) return 0;

    rgb555_to_rgb8(pal12[8], &mr, &mg, &mb); /* Exact mint header RGB (189, 255, 230) */
    pal13[0] = 0x0000;
    for (i = 1; i < 16; i++) {
        int r, g, b, out_r, out_g, out_b;
        rgb555_to_rgb8(com_pal1[i], &r, &g, &b);
        if (i == 15) {
            pal13[i] = pal12[8];
        } else if (i == 4) {
            pal13[i] = pal12[1]; /* Exact native header vibrant wireless green (0,156,58) */
        } else if (i == 2 || i == 5 || i == 8) {
            /* Neutral grey/slate drop-shadow entries: multiply onto mint and soften to 55%
             * strength so the 1px drop shadow is a silky, subtle sage-mint whisper (0 blotches). */
            int tr = (r * mr) / 255;
            int tg = (g * mg) / 255;
            int tb = (b * mb) / 255;
            out_r = mr + ((tr - mr) * 55) / 100;
            out_g = mg + ((tg - mg) * 55) / 100;
            out_b = mb + ((tb - mb) * 55) / 100;
            pal13[i] = hdr_rgb555(out_r, out_g, out_b);
        } else {
            /* Green core & smooth green-on-white AA entries: preserve exact luminance & hue
             * by tinting white->mint proportionally per channel (monotonically smooth!). */
            out_r = (r * mr) / 255;
            out_g = (g * mg) / 255;
            out_b = (b * mb) / 255;
            pal13[i] = hdr_rgb555(out_r, out_g, out_b);
        }
    }

    /* Switch Main BG2 header belt tiles to Pal 13 and fill entire belt with Pal 13[15] (exact mint) */
    set_header_belt_palette(13);
    for (py = 0; py < 32; py++) {
        for (px = 0; px < 192; px++) {
            main_header_set_px(bg_chr, px, py, 15);
        }
    }

    /* 1. "Calc" (px 22..78, py 45..67) -> dst px=8..64, py=4..26 (native 1:1 indices!) */
    for (spx = 22; spx <= 78; spx++) {
        for (spy = 45; spy <= 67; spy++) {
            uint8_t sc;
            if (spx == 78 && spy <= 53) continue;
            sc = com_home_get_px(com_ch, spx, spy);
            if (sc != 0 && sc != 15) {
                main_header_set_px(bg_chr, 8 + (spx - 22), 4 + (spy - 45), sc);
            }
        }
    }
    /* 2. "." (i-dot px 129..135, py 44..49) -> dst px=65..71, py=20..25 (on baseline) */
    for (spx = 129; spx <= 135; spx++) {
        for (spy = 44; spy <= 49; spy++) {
            uint8_t sc = com_home_get_px(com_ch, spx, spy);
            if (sc != 0 && sc != 15) {
                main_header_set_px(bg_chr, 65 + (spx - 129), 20 + (spy - 44), sc);
            }
        }
    }
    /* 3. "Battle" (px 27..102, py 71..93) -> dst px=79..154, py=4..26 */
    for (spx = 27; spx <= 102; spx++) {
        for (spy = 71; spy <= 93; spy++) {
            uint8_t sc = com_home_get_px(com_ch, spx, spy);
            if (sc != 0 && sc != 15) {
                main_header_set_px(bg_chr, 79 + (spx - 27), 4 + (spy - 71), sc);
            }
        }
    }

    AppHeap_Free(com_ch);
    return 1;
}

void MenuPatch_PatchHeaderBeltText(const char *label) {
    uint16_t bg2cnt = NDS_REG16(0x0400000Cu);
    uint32_t chr_off = (uint32_t)((bg2cnt >> 2) & 0x0Fu) * 0x4000u;
    uint8_t *bg_chr = &g_nds_vram[NDS_VRAM_MAIN_BG_OFF + chr_off];
    /* MainBG Pal 12 wireless green-on-mint smooth AA ramp (8=mint bg -> 1=solid green;
     * drops 1/9 grazing fringe so procedural serif weight harmonizes cleanly with ROM text) */
    static const uint8_t ramp[10] = { 8, 8, 7, 6, 5, 4, 3, 2, 1, 1 };
    int px, py, i, cur_x = 0, ss_w, out_w, out_h;
    if (!label || !label[0]) return;

    /* Authentic ROM-sliced "Calc. Battle" on dedicated silky-smooth MainBG Pal 13 */
    if (strcmp(label, "Calc. Battle") == 0) {
        if (patch_header_belt_calc_battle(bg_chr)) return;
    }

    /* Other lobby headers ("Join Room", "Waiting Room", etc.) use native MainBG Pal 12 */
    set_header_belt_palette(12);
    for (py = 0; py < 32; py++) {
        for (px = 0; px < 192; px++) {
            main_header_set_px(bg_chr, px, py, 8);
        }
    }

    /* Rasterize lobby header text into 2x supersampled buffer, then box-downsample cleanly */
    memset(g_ss_buf, 0, sizeof(g_ss_buf));
    for (i = 0; label[i] != '\0'; i++) {
        int adv = ss_draw_serif_glyph(cur_x, label[i]);
        cur_x += adv + 2;
        if (cur_x > SS_W - 40) break;
    }
    ss_w = (cur_x > 2) ? (cur_x - 2) : 0;
    out_w = (ss_w * 10) / 26;
    if (out_w > 176) out_w = 176;
    out_h = 23; /* py 4..26 -> clean clearance above bottom divider */

    for (py = 0; py < out_h; py++) {
        int sy0 = (py * 26) / 10;
        int dst_py = 4 + py;
        if (dst_py < 2 || dst_py > 29) continue;
        for (px = 0; px < out_w; px++) {
            int sx0 = (px * 26) / 10;
            int dst_px = 8 + px;
            int sum = 0, dx, dy;
            if (dst_px < 4 || dst_px > 187) continue;
            for (dy = 0; dy < 3; dy++) {
                int sy = sy0 + dy;
                if (sy < 0 || sy >= SS_H) continue;
                for (dx = 0; dx < 3; dx++) {
                    int sx = sx0 + dx;
                    if (sx >= 0 && sx < SS_W && g_ss_buf[sy * SS_W + sx]) sum++;
                }
            }
            if (sum > 0) {
                main_header_set_px(bg_chr, dst_px, dst_py, ramp[sum]);
            }
        }
    }
}

/* ---- Task 1B: Wireless Menu Button 0 Footer Bar ("[DS] Download" -> NFTR "Online") ---- */

static inline void wireless_footer_set_px(uint8_t *vram, int px, int lvx, uint8_t c) {
    /* OAM[1](tx=0,ty=13), OAM[6](tx=9,ty=13), OAM[10](tx=18,ty=13), px in [8..191] */
    static const int base_tx[3] = { 0, 9, 18 };
    int off = px - 8;
    int chunk = off / 64;
    int ly = off % 64;
    if (chunk < 0 || chunk > 2) return;
    sub_obj_set_px(vram, base_tx[chunk] * 8 + lvx, 13 * 8 + ly, c);
}

static void footer_nftr_set_px(void *ctx, int px, int py, uint8_t c) {
    /* Footer bar interior spans lvx = 24 (top, py=0) down to lvx = 5 (bottom, py=19) */
    uint8_t *vram = (uint8_t *)ctx;
    int lvx = 24 - py;
    if (px < 14 || px > 179 || lvx < 5 || lvx > 24) return;
    wireless_footer_set_px(vram, px, lvx, c);
}

void MenuPatch_PatchWirelessCalcFooterOnline(void) {
    uint8_t *vram = &g_nds_vram[NDS_VRAM_SUB_OBJ_OFF];
    /* Wireless SubOBJ Pal 1: 9 = mint bar fill, 11/13 = crisp white-on-mint AA, 15 = pure white */
    static const uint8_t white_ramp[4] = { 11, 11, 13, 15 };
    int px, lvx;

    /* 1. Clear interior mint bar (px 14..179, lvx 5..24), preserving rounded green borders */
    for (lvx = 5; lvx <= 24; lvx++) {
        for (px = 14; px <= 179; px++) {
            wireless_footer_set_px(vram, px, lvx, 9);
        }
    }

    /* 2. Render crisp, optically centered "Online" using the user's loaded general_eu_14.NFTR */
    WebUi_BlitNftrTextTransient("Online", footer_nftr_set_px, vram, 14, 0, 166, 20, white_ramp);
}

/* ---- Task 2: Dynamic "Calculation Battle × 50" / "× 100" Result Header Patcher ---- */

void MenuPatch_PatchCalcBattleHeaderCount(int questionCount) {
    uint16_t bg2cnt = NDS_REG16(0x0400000Cu);
    uint32_t chr_off = (uint32_t)((bg2cnt >> 2) & 0x0Fu) * 0x4000u;
    uint8_t *bg_chr = &g_nds_vram[NDS_VRAM_MAIN_BG_OFF + chr_off];
    static const uint8_t ramp[10] = { 8, 8, 7, 6, 5, 4, 3, 2, 1, 1 };
    const char *patchStr;
    int clear_x0, clear_x1, dst_x0, scale_x_num, scale_x_den;
    int px, py, i, cur_x = 0, ss_w, out_w, out_h;

    if (questionCount == 50) {
        /* Preserve ROM's "Calculation Battle × " (px 0..165); replace "30" (px 168..187) with "50" */
        patchStr = "50";
        clear_x0 = 166;
        clear_x1 = 190;
        dst_x0   = 168;
        scale_x_num = 26;
        scale_x_den = 10;
    } else if (questionCount == 100) {
        /* Preserve ROM's "Calculation Battle" (px 0..149); replace "× 30" (px 154..187) with "×100" */
        patchStr = "*100";
        clear_x0 = 151;
        clear_x1 = 191;
        dst_x0   = 152;
        scale_x_num = 28;
        scale_x_den = 10;
    } else {
        return;
    }

    for (py = 2; py <= 30; py++) {
        for (px = clear_x0; px <= clear_x1; px++) {
            main_header_set_px(bg_chr, px, py, 8);
        }
    }

    memset(g_ss_buf, 0, sizeof(g_ss_buf));
    for (i = 0; patchStr[i] != '\0'; i++) {
        int adv = ss_draw_serif_glyph(cur_x, patchStr[i]);
        cur_x += adv + ((questionCount == 100) ? 1 : 2);
        if (cur_x > SS_W - 32) break;
    }
    ss_w = (cur_x > 2) ? (cur_x - 2) : 0;
    out_w = (ss_w * scale_x_den) / scale_x_num;
    if (dst_x0 + out_w > 190) out_w = 190 - dst_x0;
    out_h = 23;

    for (py = 0; py < out_h; py++) {
        int sy0 = (py * 24) / 10;
        int dst_py = 4 + py;
        if (dst_py < 2 || dst_py > 29) continue;
        for (px = 0; px < out_w; px++) {
            int sx0 = (px * scale_x_num) / scale_x_den;
            int dst_px = dst_x0 + px;
            int sum = 0, dx, dy;
            if (dst_px < clear_x0 || dst_px > 189) continue;
            for (dy = 0; dy < 3; dy++) {
                int sy = sy0 + dy;
                if (sy < 0 || sy >= SS_H) continue;
                for (dx = 0; dx < 3; dx++) {
                    int sx = sx0 + dx;
                    if (sx >= 0 && sx < SS_W && g_ss_buf[sy * SS_W + sx]) sum++;
                }
            }
            if (sum > 0) {
                main_header_set_px(bg_chr, dst_px, dst_py, ramp[sum]);
            }
        }
    }
}

/* ---- Task 3: Redesigned SCENE_WIRELESS_MENU (Clean 2-Line ROM Title + 3 Uniform Buttons + Live Counts) ---- */

#define WMENU_SUB_BG3_SCR_OFF  0x02000u
#define WMENU_SUB_BG3_CHR_OFF  0x0C000u

static inline uint16_t wmenu_rgb555(int r, int g, int b) {
    return (uint16_t)(((r >> 3) & 31) | (((g >> 3) & 31) << 5) | (((b >> 3) & 31) << 10));
}

static void wmenu_sub_set_px(void *ctx, int px, int py, uint8_t c) {
    uint8_t *chr = (uint8_t *)ctx;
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

static void wmenu_fill_rect(uint8_t *chr, int x, int y, int w, int h, uint8_t c) {
    int ix, iy;
    for (iy = y; iy < y + h; iy++) {
        for (ix = x; ix < x + w; ix++) {
            wmenu_sub_set_px(chr, ix, iy, c);
        }
    }
}

/* Shared structural indices identical across BOTH SubBG Pal 13 (ROM glyphs) & SubBG Pal 14 (NFTR pills):
 *   1 = official straight-down drop shadow grey (189,189,189)
 *   4 = official wireless green button border (0,156,58)
 *   9 = pressed-button soft mint tint (206,246,224)
 *  15 = pure white page & idle button face (255,255,255)
 * Because both palettes share identical RGBs at 1, 4, 9, 15, buttons cross the px=80 tile boundary seamlessly! */
#define WMENU_COL_SHADOW  1
#define WMENU_COL_BORDER  4
#define WMENU_COL_MINT    9
#define WMENU_COL_WHITE   15

/* Draw an official Brain Age 5px-radius rounded pill silhouette */
static void wmenu_fill_pill_shape(uint8_t *chr, int x, int y, int w, int h, uint8_t col) {
    wmenu_fill_rect(chr, x + 5, y,     w - 10, h,      col);
    wmenu_fill_rect(chr, x + 3, y + 1, w - 6,  h - 2,  col);
    wmenu_fill_rect(chr, x + 2, y + 2, w - 4,  h - 4,  col);
    wmenu_fill_rect(chr, x + 1, y + 3, w - 2,  h - 6,  col);
    wmenu_fill_rect(chr, x,     y + 5, w,      h - 10, col);
}

static void wmenu_draw_rounded_box(uint8_t *chr, int x, int y, int w, int h,
                                   uint8_t fill, uint8_t border, int pressed) {
    int by = pressed ? (y + 2) : y;

    /* Official Brain Age straight-down rounded-pill drop shadow (dx=0, dy=+4px, uniform light grey!) */
    if (!pressed) {
        wmenu_fill_pill_shape(chr, x, y + 4, w, h, WMENU_COL_SHADOW);
    }

    /* Official 2px rounded wireless-green outer border (5px corner radius matching Com_HomeR_US) */
    wmenu_fill_pill_shape(chr, x, by, w, h, border);

    /* Crisp 2px-inset inner face following exact rounded corner geometry */
    wmenu_fill_rect(chr, x + 5, by + 2, w - 10, h - 4,  fill);
    wmenu_fill_rect(chr, x + 4, by + 3, w - 8,  h - 6,  fill);
    wmenu_fill_rect(chr, x + 3, by + 4, w - 6,  h - 8,  fill);
    wmenu_fill_rect(chr, x + 2, by + 5, w - 4,  h - 10, fill);
}

static void wmenu_draw_pill(uint8_t *chr, int x, int y, int w, int h, uint8_t fill, uint8_t border) {
    wmenu_fill_rect(chr, x + 3, y,     w - 6, h,     border);
    wmenu_fill_rect(chr, x + 1, y + 1, w - 2, h - 2, border);
    wmenu_fill_rect(chr, x,     y + 3, w,     h - 6, border);
    wmenu_fill_rect(chr, x + 3, y + 1, w - 6, h - 2, fill);
    wmenu_fill_rect(chr, x + 1, y + 2, w - 2, h - 4, fill);
}

static void wmenu_draw_dot(uint8_t *chr, int cx, int cy, uint8_t c) {
    wmenu_fill_rect(chr, cx - 1, cy - 2, 3, 5, c);
    wmenu_fill_rect(chr, cx - 2, cy - 1, 5, 3, c);
}

/* Blit 1:1 native ROM-sliced rectangle from Com_HomeR_US_ch.cmp directly onto SubBG Pal 13
 * (bit-for-bit unmodified Communication_pl.bin Pal 1 indices -> 0 downscaling, 0 quantization!) */
static void wmenu_blit_com_native_1to1(uint8_t *bg3_chr, const uint8_t *com_vram,
                                       int src_x0, int src_x1, int src_y0, int src_y1,
                                       int dst_x0, int dst_y0) {
    int spx, spy;
    for (spy = src_y0; spy <= src_y1; spy++) {
        int dy = dst_y0 + (spy - src_y0);
        for (spx = src_x0; spx <= src_x1; spx++) {
            uint8_t sc = com_home_get_px(com_vram, spx, spy);
            if (sc != 0 && sc != 15) {
                wmenu_sub_set_px(bg3_chr, dst_x0 + (spx - src_x0), dy, sc);
            }
        }
    }
}

/* 4x supersampled raster helpers for native 22px bold serif '5' and '1' composited directly onto
 * Communication_pl.bin Pal 1 (SubBG Pal 13) with smooth AA + silky native 1px drop shadow! */
#define DIG_SS_W 68
#define DIG_SS_H 92
static uint8_t g_dig_ss[DIG_SS_W * DIG_SS_H];

static void dig_rect(int x0, int y0, int x1, int y1, uint8_t val) {
    int x, y;
    if (x0 < 0) x0 = 0;
    if (y0 < 0) y0 = 0;
    if (x1 > DIG_SS_W) x1 = DIG_SS_W;
    if (y1 > DIG_SS_H) y1 = DIG_SS_H;
    for (y = y0; y < y1; y++) {
        for (x = x0; x < x1; x++) g_dig_ss[y * DIG_SS_W + x] = val;
    }
}

static void dig_disc(int cx, int cy, int rx, int ry, uint8_t val) {
    int x, y;
    int rx2 = rx * rx, ry2 = ry * ry, lim = rx2 * ry2;
    for (y = cy - ry; y <= cy + ry; y++) {
        int dy, dy2;
        if (y < 0 || y >= DIG_SS_H) continue;
        dy = y - cy; dy2 = dy * dy;
        for (x = cx - rx; x <= cx + rx; x++) {
            int dx;
            if (x < 0 || x >= DIG_SS_W) continue;
            dx = x - cx;
            if (dx * dx * ry2 + dy2 * rx2 <= lim) g_dig_ss[y * DIG_SS_W + x] = val;
        }
    }
}

static void dig_ring(int cx, int cy, int orx, int ory, int irx, int iry,
                     int x0, int x1, int y0, int y1) {
    int x, y;
    int orx2 = orx * orx, ory2 = ory * ory, olim = orx2 * ory2;
    int irx2 = irx * irx, iry2 = iry * iry, ilim = irx2 * iry2;
    for (y = y0; y < y1; y++) {
        int dy, dy2;
        if (y < 0 || y >= DIG_SS_H) continue;
        dy = y - cy; dy2 = dy * dy;
        for (x = x0; x < x1; x++) {
            int dx, dx2;
            if (x < 0 || x >= DIG_SS_W) continue;
            dx = x - cx; dx2 = dx * dx;
            if (dx2 * ory2 + dy2 * orx2 <= olim && dx2 * iry2 + dy2 * irx2 >= ilim) {
                g_dig_ss[y * DIG_SS_W + x] = 1;
            }
        }
    }
}

static void dig_diag(int x0, int y0, int x1, int y1, int lw, int rw) {
    int y, dy = y1 - y0;
    int ya = (y0 < y1) ? y0 : y1;
    int yb = (y0 < y1) ? y1 : y0;
    if (dy == 0) return;
    for (y = ya; y <= yb; y++) {
        int cx = x0 + ((x1 - x0) * (y - y0)) / dy;
        dig_rect(cx - lw, y, cx + rw + 1, y + 1, 1);
    }
}

static uint8_t nearest_com_glyph_pal(const uint16_t *pal13, int tr, int tg, int tb) {
    /* Search only authentic Com_HomeR_US Pal 1 glyph/shadow/AA indices (exclude 0, 1=btn shadow, 9=mint) */
    static const uint8_t kAllowed[13] = { 2, 3, 4, 5, 6, 7, 8, 10, 11, 12, 13, 14, 15 };
    int best_idx = 15, best_d = 0x7fffffff, i;
    for (i = 0; i < 13; i++) {
        int idx = kAllowed[i], r, g, b, dr, dg, db, d;
        rgb555_to_rgb8(pal13[idx], &r, &g, &b);
        dr = r - tr; dg = g - tg; db = b - tb;
        d = dr * dr + dg * dg + db * db;
        if (d < best_d) { best_d = d; best_idx = idx; }
    }
    return (uint8_t)best_idx;
}

/* Render true 1:1 native-height (21px cap = py 71..91) bold serif '5' (16x22) or '1' (13x22)
 * using 4x supersampled geometry + smooth 1px drop shadow composited onto Communication_pl.bin Pal 1. */
static void wmenu_blit_native_digit(uint8_t *bg3_chr, const uint16_t *pal13,
                                    char ch, int dst_x0, int dst_y0, uint8_t faceCol) {
    uint8_t cov[20 * 24];
    int out_w, out_h = 22;
    int px, py, sx, sy;
    int bg_r = 255, bg_g = 255, bg_b = 255;

    if (faceCol == WMENU_COL_MINT) {
        rgb555_to_rgb8(pal13[WMENU_COL_MINT], &bg_r, &bg_g, &bg_b);
    }

    memset(g_dig_ss, 0, sizeof(g_dig_ss));
    if (ch == '5') {
        /* Exact 16x21px (64x84 at 4x) bold serif '5' matching ROM '3' & '0':
         * crisp flat top bar, vertical upper-left stem ending at waist (y=38),
         * WIDE-OPEN lower-left white gap (y=39..62 completely clear on left!),
         * lush 14ss bold right/bottom curve + round bottom-left ball terminal. */
        out_w = 16;
        dig_rect(14, 0, 56, 10, 1);                 /* crisp bold flat top bar */
        dig_rect(51, 0, 57, 13, 1);                 /* subtle Times top-right serif drop */
        dig_rect(12, 2, 22, 38, 1);                 /* clean upper-left stem ending at waist */
        /* Smooth lush lower bowl (matching ROM '3' bottom bowl thickness 14ss = 3.5px) */
        dig_ring(31, 56, 29, 28, 14, 18, 16, 61, 29, 84);
        /* Clean horizontal-to-curved shoulder connecting upper stem into bowl */
        dig_rect(13, 30, 34, 38, 1);
        /* Guarantee WIDE-OPEN lower-left white counter between stem (y=38) and ball (y=63)! */
        dig_rect(0, 39, 30, 62, 0);
        /* Lush 4x4px bottom-left ball terminal matching ROM '3' (py 86..90) */
        dig_disc(13, 70, 8, 8, 1);
        dig_rect(12, 74, 32, 84, 1);                /* smooth join into bottom curve */
    } else {
        /* Exact 13x21px (52x84 at 4x) bold serif '1' matching ROM '0' 3.5px stem weight:
         * 14ss bold vertical stem, graceful swept Times top-left beak, bracketed base serif. */
        out_w = 13;
        dig_rect(20, 0, 34, 80, 1);                 /* 14ss (3.5px) bold vertical stem */
        dig_diag(22, 1, 7, 14, 3, 4);               /* graceful swept Times top-left beak */
        dig_rect(6, 12, 16, 17, 1);                 /* crisp beak tip */
        dig_rect(6, 76, 46, 84, 1);                 /* crisp 2px base serif */
        dig_rect(14, 71, 39, 77, 1);                /* smooth serif brackets */
    }

    memset(cov, 0, sizeof(cov));
    for (py = 0; py < out_h; py++) {
        for (px = 0; px < out_w; px++) {
            int sum = 0;
            for (sy = 0; sy < 4; sy++) {
                int y4 = py * 4 + sy;
                if (y4 >= DIG_SS_H) continue;
                for (sx = 0; sx < 4; sx++) {
                    int x4 = px * 4 + sx;
                    if (x4 < DIG_SS_W && g_dig_ss[y4 * DIG_SS_W + x4]) sum++;
                }
            }
            cov[py * 20 + px] = (uint8_t)((sum * 255) / 16);
        }
    }

    /* Composite soft 1px drop shadow (dx=+1, dy=+1) + smooth vibrant wireless green foreground
     * and map directly onto Communication_pl.bin Pal 1's 13 authentic glyph/AA/shadow entries! */
    for (py = 0; py < out_h + 1; py++) {
        for (px = 0; px < out_w + 1; px++) {
            int fg   = (px < out_w && py < out_h) ? cov[py * 20 + px] : 0;
            int shad = (px > 0 && py > 0 && (px - 1) < out_w && (py - 1) < out_h)
                     ? cov[(py - 1) * 20 + (px - 1)] : 0;
            int sr, sg, sb, r, g, b, sa;
            uint8_t palIdx;
            if (fg == 0 && shad < 20) continue;

            /* Layer 1: soft native slate-grey shadow (58,74,66) at 82% peak opacity over face */
            sa = (shad * 210) / 255;
            sr = (bg_r * (255 - sa) + 58 * sa) / 255;
            sg = (bg_g * (255 - sa) + 74 * sa) / 255;
            sb = (bg_b * (255 - sa) + 66 * sa) / 255;

            /* Layer 2: vibrant official wireless green (0,156,58) over shadowed layer */
            r = (sr * (255 - fg) + 0   * fg) / 255;
            g = (sg * (255 - fg) + 156 * fg) / 255;
            b = (sb * (255 - fg) + 58  * fg) / 255;

            palIdx = nearest_com_glyph_pal(pal13, r, g, b);
            if (palIdx != 15) {
                wmenu_sub_set_px(bg3_chr, dst_x0 + px, dst_y0 + py, palIdx);
            }
        }
    }
}

static void wmenu_draw_mode_button(uint8_t *bg3_chr, const uint8_t *com_vram,
                                   const uint16_t *pal13,
                                   int y0, int modeCount, int onlineOk, int waiting, int pressed) {
    const int x0 = 6;
    const int w  = 180; /* px 6..185: matches official Com_HomeR_US 180px button width! */
    const int h  = 44;
    const int oy = pressed ? 2 : 0;
    const uint8_t faceCol   = pressed ? WMENU_COL_MINT : WMENU_COL_WHITE;
    const uint8_t borderCol = WMENU_COL_BORDER;
    /* SubBG Pal 14 NFTR text ramps (tiles px >= 80) */
    static const uint8_t muted_ramp[4] = { 7, 6, 5, 5 };
    static const uint8_t live_ramp[4]  = { 11, 10, 8, 8 };
    /* Exact 1:1 native ROM pixel column (strictly inside px < 80 -> SubBG Pal 13!):
     *   × (18px: 107..124) at px=12..29, uniform 3px gap -> first digit at px=32!
     *   × 100 ends cleanly at px=78 (px=79 pure white, tile split at px=80!). */
    const int timesX = x0 + 6;   /* px = 12 */
    const int digitX = 32;       /* exact same x for '3', '5', and '1'! */
    const int romY   = y0 + 10 + oy; /* ROM py=70..93 -> cap top y0+11, baseline y0+31 */
    char badge[24];

    /* 1. Official rounded-pill DS button with straight-down (dx=0, dy=+4) grey drop shadow */
    wmenu_draw_rounded_box(bg3_chr, x0, y0, w, h, faceCol, borderCol, pressed);

    /* 2. Left side (SubBG Pal 13 = exact Communication_pl.bin Pal 1):
     *    1:1 native ROM '×', '3', '0' + matched 1:1 native 22px bold serif '5' & '1' */
    wmenu_blit_com_native_1to1(bg3_chr, com_vram, 107, 124, 72, 90, timesX, romY + 2);

    if (modeCount == 30) {
        wmenu_blit_com_native_1to1(bg3_chr, com_vram, 130, 146, 70, 93, digitX,      romY);
        wmenu_blit_com_native_1to1(bg3_chr, com_vram, 147, 163, 70, 93, digitX + 17, romY);
    } else if (modeCount == 50) {
        wmenu_blit_native_digit(bg3_chr, pal13, '5', digitX, romY + 1, faceCol);
        wmenu_blit_com_native_1to1(bg3_chr, com_vram, 147, 163, 70, 93, digitX + 17, romY);
    } else {
        wmenu_blit_native_digit(bg3_chr, pal13, '1', digitX, romY + 1, faceCol);
        wmenu_blit_com_native_1to1(bg3_chr, com_vram, 147, 163, 70, 93, digitX + 14, romY);
        wmenu_blit_com_native_1to1(bg3_chr, com_vram, 147, 163, 70, 93, digitX + 30, romY);
    }

    /* 3. Right side (strictly px >= 80 -> SubBG Pal 14): live queue pill or muted status */
    if (onlineOk == 1 && waiting >= 1) {
        int tw, pillW, pillX, pillY;
        snprintf(badge, sizeof(badge), "%d Waiting", waiting);
        tw = WebUi_BlitNftrTextTransientAligned(badge, 0, 0, 0, 0, 0, 0, 0, live_ramp);
        /* 4px left pad + 5px dot + 4px dot-to-num gap + tw + 5px right pad = tw + 18 */
        pillW = tw + 18;
        if (pillW > 99) pillW = 99;
        pillX = (x0 + w - 6) - pillW; /* right edge at px=180 (4px inside border), pillX >= 81! */
        if (pillX < 81) pillX = 81;   /* never cross into Pal 13 numeral tiles (px < 80) */
        pillY = y0 + 9 + oy;          /* 26px tall pill (y0+9..y0+34) so 'g' sits cleanly inside */
        wmenu_draw_pill(bg3_chr, pillX, pillY, pillW, 26, WMENU_COL_MINT, 2);
        wmenu_draw_dot(bg3_chr, pillX + 6, pillY + 12, 3);
        WebUi_BlitNftrTextTransientAligned(badge, wmenu_sub_set_px, bg3_chr,
                                           pillX + 13, pillY - 1, pillW - 17, 26, -1, live_ramp);
    } else {
        if (onlineOk == 1) {
            snprintf(badge, sizeof(badge), "0 Waiting");
        } else if (onlineOk == 0) {
            snprintf(badge, sizeof(badge), "Offline");
        } else {
            snprintf(badge, sizeof(badge), "...");
        }
        WebUi_BlitNftrTextTransientAligned(badge, wmenu_sub_set_px, bg3_chr,
                                           84, y0 + oy, (x0 + w - 8) - 84, h, 1, muted_ramp);
    }
}

void MenuPatch_DrawWirelessMenu(int pressedIdx, int forceRedraw) {
    static int s_lastPressed = -99;
    static uint32_t s_lastQueueVer = 0xFFFFFFFFu;
    static uint8_t s_lastLeftHanded = 255u;
    uint16_t *sub_bg3_scr = (uint16_t *)&g_nds_vram[NDS_VRAM_SUB_BG_OFF + WMENU_SUB_BG3_SCR_OFF];
    uint8_t  *sub_bg3_chr = &g_nds_vram[NDS_VRAM_SUB_BG_OFF + WMENU_SUB_BG3_CHR_OFF];
    uint16_t *sub_pal13   = (uint16_t *)&g_nds_pal[0x400 + 13 * 32];
    uint16_t *sub_pal14   = (uint16_t *)&g_nds_pal[0x400 + 14 * 32];
    const uint8_t  *com_vram = &g_nds_vram[NDS_VRAM_SUB_OBJ_OFF];
    const uint16_t *com_pal1 = (const uint16_t *)&g_nds_pal[0x600 + 1 * 32];
    int onlineOk = -1;
    int waits[3] = { 0, 0, 0 };
    uint32_t qVer = 0;
    int tx, ty;

    WebNet_GetQueueCounts(&onlineOk, waits, &qVer);

    if (s_lastLeftHanded != g_IsLeftHanded) {
        forceRedraw = 1;
        s_lastLeftHanded = g_IsLeftHanded;
    }
    if (!forceRedraw && pressedIdx == s_lastPressed && qVer == s_lastQueueVer) return;
    s_lastPressed = pressedIdx;
    s_lastQueueVer = qVer;

    /* SubBG Pal 13: exact copy of Communication_pl.bin Pal 1 for 100% silky-smooth native ROM glyphs!
     * Only the two indices unused by text (1=black, 9=footer bar) are assigned to official shadow grey
     * (189,189,189) and pressed-button mint tint (206,246,224). All 13 glyph/AA/shadow colors are unmodified! */
    memcpy(sub_pal13, com_pal1, 32);
    sub_pal13[0]                = 0x0000;
    sub_pal13[WMENU_COL_SHADOW] = wmenu_rgb555(189, 189, 189); /* exact official button shadow grey */
    sub_pal13[WMENU_COL_MINT]   = wmenu_rgb555(206, 246, 224); /* soft pressed button & pill mint */

    /* SubBG Pal 14: right-side tiles (px >= 80, py >= 96) for NFTR pills & status text.
     * Shares IDENTICAL indices 1 (shadow), 4 (border), 9 (mint), 15 (white) with SubBG Pal 13
     * so every button border, face, and drop shadow crosses the px=80 tile boundary seamlessly! */
    sub_pal14[0]                = 0x0000;
    sub_pal14[WMENU_COL_SHADOW] = sub_pal13[WMENU_COL_SHADOW];
    sub_pal14[2]                = wmenu_rgb555(174, 224, 196); /* mint pill border */
    sub_pal14[3]                = wmenu_rgb555(16, 180, 84);   /* bright emerald live indicator dot */
    sub_pal14[WMENU_COL_BORDER] = sub_pal13[WMENU_COL_BORDER]; /* exact official wireless green border */
    sub_pal14[5]                = wmenu_rgb555(92, 106, 98);   /* muted slate text core */
    sub_pal14[6]                = wmenu_rgb555(146, 158, 152); /* muted slate mid AA */
    sub_pal14[7]                = wmenu_rgb555(196, 204, 200); /* muted slate light AA */
    sub_pal14[8]                = wmenu_rgb555(10, 112, 54);   /* bold dark emerald active text core */
    sub_pal14[WMENU_COL_MINT]   = sub_pal13[WMENU_COL_MINT];   /* soft mint pill & pressed tint */
    sub_pal14[10]               = wmenu_rgb555(74, 170, 112);  /* bold dark emerald mid AA */
    sub_pal14[11]               = wmenu_rgb555(144, 212, 172); /* bold dark emerald light AA */
    sub_pal14[12]               = wmenu_rgb555(189, 189, 189);
    sub_pal14[13]               = wmenu_rgb555(232, 248, 240);
    sub_pal14[14]               = wmenu_rgb555(245, 252, 248);
    sub_pal14[WMENU_COL_WHITE]  = sub_pal13[WMENU_COL_WHITE];  /* pure DS paper white */

    if (forceRedraw) {
        for (ty = 0; ty < 24; ty++) {
            for (tx = 0; tx < 32; tx++) {
                uint16_t tile = (uint16_t)(ty * 32 + tx);
                /* Portrait py=32..95 uses Pal 13 (heading).
                 * Portrait py=96..255: left tiles px=0..79 use Pal 13 (ROM glyphs),
                 * right tiles px=80..191 use Pal 14 (NFTR pills & status labels).
                 * Right-Handed: py>=96 -> tx<20, px>=80 -> ty>=10.
                 * Left-Handed:  py>=96 -> tx>=12, px>=80 -> ty<14. */
                uint16_t palSlot = g_IsLeftHanded
                    ? ((tx >= 12 && ty < 14) ? 14u : 13u)
                    : ((tx < 20 && ty >= 10) ? 14u : 13u);
                sub_bg3_scr[tile] = (uint16_t)((palSlot << 12) | tile);
            }
        }
        memset(&sub_bg3_scr[24 * 32], 0, 8 * 32 * sizeof(uint16_t));
        /* Keep Sub BG0 (mint header belt) at prio 2 behind Sub BG3 at prio 1
         * and zero Sub BG3 scroll offsets (Left-Handed native sets VOFS=64). */
        NDS_REG16(0x04001008u) = (uint16_t)((NDS_REG16(0x04001008u) & ~3u) | 2u);
        NDS_REG16(0x0400100Eu) = (uint16_t)((3u << 2) | (4u << 8) | 1u);
        NDS_REG32(0x0400101Cu) = 0u;
    }

    /* Leave py=0..31 transparent (so native End/More mint header belt shines cleanly);
     * fill body py=32..255 with pure DS paper white (index 15 in BOTH Pal 13 and Pal 14!). */
    memset(sub_bg3_chr, 0, 32 * 24 * 32);
    wmenu_fill_rect(sub_bg3_chr, 0, 32, 192, 224, WMENU_COL_WHITE);

    /* 1. Clean non-button 2-line ROM-sliced "Calculation" / "Battle" page heading
     *    (exact placement & hairline divider preserved, now rendered in unmodified Pal 1!) */
    wmenu_blit_com_native_1to1(sub_bg3_chr, com_vram, 22, 169, 44, 67, 22, 36);
    wmenu_blit_com_native_1to1(sub_bg3_chr, com_vram, 27, 102, 71, 93, 58, 62);
    wmenu_fill_rect(sub_bg3_chr, 20, 90, 152, 1, 11);

    /* 2. Three uniform official-pill mode buttons (52px pitch = 44px button + 4px shadow + 4px white gap) */
    wmenu_draw_mode_button(sub_bg3_chr, com_vram, sub_pal13, 97,  30,  onlineOk, waits[0], pressedIdx == 0);
    wmenu_draw_mode_button(sub_bg3_chr, com_vram, sub_pal13, 149, 50,  onlineOk, waits[1], pressedIdx == 1);
    wmenu_draw_mode_button(sub_bg3_chr, com_vram, sub_pal13, 201, 100, onlineOk, waits[2], pressedIdx == 2);
}

const char *MenuPatch_GetWirelessMenuMsg(void) {
    /* Clean-room speech bubble text for Dr. Kawashima on SCENE_WIRELESS_MENU (0x08).
     * Clean 2-page split: Page 1 finishes sentence 1 in 3 lines; tapping More shows Page 2.
     */
    return "Connect online to battle against up to 15 other people!\n\n"
           "Choose a mode to join a public match or play with friends.";
}
