/* Software Nintendo DS 3D Geometry Engine & Scanline Rasterizer (256x192 RGBA8888). */

#include "gpu3d.h"
#include "nds_mmio.h"
#include <math.h>
#include <stdint.h>
#include <string.h>

typedef struct {
    float m[4][4];
} Mtx44;

typedef struct {
    float cx, cy, cz, cw;
    float r, g, b;
    float u, v;
} ClipVert;

/* ---- Framebuffers & Depth Buffers (256x192 + 4x RGSS MSAA) ---- */
#define GPU3D_MSAA_SAMPLES 4

__attribute__((aligned(4))) static uint8_t  g_fb_front[GPU3D_FB_SIZE];
__attribute__((aligned(4))) static uint8_t  g_fb_back[GPU3D_FB_SIZE];
__attribute__((aligned(4))) static uint32_t g_depth_back[GPU3D_WIDTH * GPU3D_HEIGHT];

/* 4x Rotated-Grid Subpixel Supersampling buffers (used when REG_DISP3DCNT bit 4 is set) */
__attribute__((aligned(4))) static uint8_t  g_msaa_rgba[GPU3D_WIDTH * GPU3D_HEIGHT * GPU3D_MSAA_SAMPLES * 4];
__attribute__((aligned(4))) static uint32_t g_msaa_depth[GPU3D_WIDTH * GPU3D_HEIGHT * GPU3D_MSAA_SAMPLES];

/* Standard 4x RGSS subsample offsets relative to pixel center (0.5, 0.5) */
static const float kRgssOffX[GPU3D_MSAA_SAMPLES] = { -0.125f,  0.375f, -0.375f,  0.125f };
static const float kRgssOffY[GPU3D_MSAA_SAMPLES] = { -0.375f, -0.125f,  0.125f,  0.375f };

/* ---- Clear / Control State ---- */
static uint8_t  g_clear_r = 0, g_clear_g = 0, g_clear_b = 0, g_clear_a = 0;
static uint32_t g_clear_depth = 0x00FFFFFFu;
static uint32_t g_msaa_cleared_rgba = 0u;
static uint32_t g_msaa_cleared_depth = 0u;
static int      g_msaa_full_cleared = 0;
static int      g_aa_used_frame = 0;
static int      g_dirty_min_x = GPU3D_WIDTH, g_dirty_max_x = -1;
static int      g_dirty_min_y = GPU3D_HEIGHT, g_dirty_max_y = -1;
static int32_t  g_hoffset = 0;
static int      g_back_dirty = 0;
static uint32_t g_tri_count_cur = 0;
static uint32_t g_tri_count_last = 0;

/* ---- Viewport (DS coords: y1=bottom, y2=top) ---- */
static int g_vp_x1 = 0, g_vp_y1 = 0, g_vp_x2 = 255, g_vp_y2 = 191;

/* ---- Matrix Stacks ---- */
static int   g_mtx_mode = 0; /* 0=PROJ, 1=POS, 2=POS_VEC, 3=TEX */
static Mtx44 g_mtx_proj;
static Mtx44 g_mtx_pos;
static Mtx44 g_mtx_vec;
static Mtx44 g_mtx_tex;

static Mtx44 g_stack_proj[2];
static int   g_sp_proj = 0;
static Mtx44 g_stack_pos[32];
static Mtx44 g_stack_vec[32];
static int   g_sp_pos = 0;

/* ---- Material, Lighting & Shininess State ---- */
static float   g_dif_r = 1.0f, g_dif_g = 1.0f, g_dif_b = 1.0f;
static float   g_amb_r = 0.0f, g_amb_g = 0.0f, g_amb_b = 0.0f;
static float   g_spe_r = 0.0f, g_spe_g = 0.0f, g_spe_b = 0.0f;
static float   g_emi_r = 0.0f, g_emi_g = 0.0f, g_emi_b = 0.0f;
static int     g_use_shininess = 0;
static uint8_t g_shininess_lut[128];

static float   g_light_dir[4][3];
static float   g_light_col[4][3];

/* ---- Vertex / Primitive Assembly State ---- */
static int      g_in_begin = 0;
static uint32_t g_prim_type = 0; /* 0=TRI, 1=QUAD, 2=TRI_STRIP, 3=QUAD_STRIP */
static uint32_t g_pending_poly_attr = 0x001F00C0u;
static uint32_t g_active_poly_attr  = 0x001F00C0u;
static uint32_t g_tex_param = 0;
static uint32_t g_pltt_base = 0;

static float    g_cur_r = 1.0f, g_cur_g = 1.0f, g_cur_b = 1.0f;
static float    g_cur_u = 0.0f, g_cur_v = 0.0f;
static int16_t  g_vtx_x = 0, g_vtx_y = 0, g_vtx_z = 0; /* 4.12 fixed */

static ClipVert g_vbuf[4];
static int      g_vbuf_cnt = 0;
static int      g_strip_parity = 0;

/* ---- Helpers ---- */

static inline float clamp01(float v) {
    if (v < 0.0f) return 0.0f;
    if (v > 1.0f) return 1.0f;
    return v;
}

static inline uint8_t c5to8(uint32_t c5) {
    return (uint8_t)((c5 << 3) | (c5 >> 2));
}

static inline float c5tof(uint32_t c5) {
    return (float)c5 * (1.0f / 31.0f);
}

static inline int32_t sign_ext10(uint32_t v) {
    v &= 0x3FFu;
    return (v & 0x200u) ? (int32_t)(v | 0xFFFFFC00u) : (int32_t)v;
}

static inline float fx32_to_f(int32_t v) {
    return (float)v * (1.0f / 4096.0f);
}

static void mtx_identity(Mtx44 *m) {
    memset(m, 0, sizeof(*m));
    m->m[0][0] = 1.0f;
    m->m[1][1] = 1.0f;
    m->m[2][2] = 1.0f;
    m->m[3][3] = 1.0f;
}

/* Row-vector multiply: dst = a * b */
static void mtx_mul(Mtx44 *dst, const Mtx44 *a, const Mtx44 *b) {
    Mtx44 r;
    int i, j;
    for (i = 0; i < 4; i++) {
        float a0 = a->m[i][0], a1 = a->m[i][1], a2 = a->m[i][2], a3 = a->m[i][3];
        for (j = 0; j < 4; j++) {
            r.m[i][j] = a0 * b->m[0][j] + a1 * b->m[1][j] + a2 * b->m[2][j] + a3 * b->m[3][j];
        }
    }
    *dst = r;
}

static void mtx_mul_vec33(Mtx44 *dst, const Mtx44 *op, const Mtx44 *cur) {
    Mtx44 r;
    int i, j;
    mtx_identity(&r);
    for (i = 0; i < 3; i++) {
        float a0 = op->m[i][0], a1 = op->m[i][1], a2 = op->m[i][2];
        for (j = 0; j < 3; j++) {
            r.m[i][j] = a0 * cur->m[0][j] + a1 * cur->m[1][j] + a2 * cur->m[2][j];
        }
    }
    *dst = r;
}

static inline int is_aa_enabled(void) {
    return (NDS_REG16(0x04000060U) & 0x0010u) != 0u;
}

static void clear_msaa_rect(int x0, int x1, int y0, int y1, uint32_t clear_px, uint32_t clear_d) {
    int y, x;
    uint32_t *rgba32 = (uint32_t *)g_msaa_rgba;
    for (y = y0; y <= y1; y++) {
        uint32_t row_base = (uint32_t)y * GPU3D_WIDTH;
        for (x = x0; x <= x1; x++) {
            uint32_t sbase = (row_base + (uint32_t)x) * GPU3D_MSAA_SAMPLES;
            rgba32[sbase + 0u] = clear_px;
            rgba32[sbase + 1u] = clear_px;
            rgba32[sbase + 2u] = clear_px;
            rgba32[sbase + 3u] = clear_px;
            g_msaa_depth[sbase + 0u] = clear_d;
            g_msaa_depth[sbase + 1u] = clear_d;
            g_msaa_depth[sbase + 2u] = clear_d;
            g_msaa_depth[sbase + 3u] = clear_d;
        }
    }
}

static void clear_backbuffer(void) {
    int i;
    uint32_t px = (uint32_t)g_clear_r
                | ((uint32_t)g_clear_g << 8)
                | ((uint32_t)g_clear_b << 16)
                | ((uint32_t)g_clear_a << 24);

    if (is_aa_enabled()) {
        if (!g_msaa_full_cleared || g_msaa_cleared_rgba != px || g_msaa_cleared_depth != g_clear_depth) {
            clear_msaa_rect(0, GPU3D_WIDTH - 1, 0, GPU3D_HEIGHT - 1, px, g_clear_depth);
            g_msaa_cleared_rgba = px;
            g_msaa_cleared_depth = g_clear_depth;
            g_msaa_full_cleared = 1;
        } else if (g_dirty_min_x <= g_dirty_max_x && g_dirty_min_y <= g_dirty_max_y) {
            clear_msaa_rect(g_dirty_min_x, g_dirty_max_x, g_dirty_min_y, g_dirty_max_y, px, g_clear_depth);
        }
    } else {
        if (px == 0u) {
            memset(g_fb_back, 0, sizeof(g_fb_back));
        } else {
            uint32_t *dst = (uint32_t *)g_fb_back;
            for (i = 0; i < GPU3D_WIDTH * GPU3D_HEIGHT; i++) {
                dst[i] = px;
            }
        }
        for (i = 0; i < GPU3D_WIDTH * GPU3D_HEIGHT; i++) {
            g_depth_back[i] = g_clear_depth;
        }
    }
    g_dirty_min_x = GPU3D_WIDTH;
    g_dirty_max_x = -1;
    g_dirty_min_y = GPU3D_HEIGHT;
    g_dirty_max_y = -1;
    g_aa_used_frame = 0;
    g_tri_count_cur = 0;
}

static void resolve_msaa_to_front(void) {
    uint32_t clear_px = (uint32_t)g_clear_r
                      | ((uint32_t)g_clear_g << 8)
                      | ((uint32_t)g_clear_b << 16)
                      | ((uint32_t)g_clear_a << 24);
    int i, y, x;

    if (clear_px == 0u) {
        memset(g_fb_front, 0, sizeof(g_fb_front));
    } else {
        uint32_t *dst32 = (uint32_t *)g_fb_front;
        for (i = 0; i < GPU3D_WIDTH * GPU3D_HEIGHT; i++) {
            dst32[i] = clear_px;
        }
    }

    if (g_dirty_min_x > g_dirty_max_x || g_dirty_min_y > g_dirty_max_y) {
        return;
    }

    for (y = g_dirty_min_y; y <= g_dirty_max_y; y++) {
        uint32_t row_base = (uint32_t)y * GPU3D_WIDTH;
        for (x = g_dirty_min_x; x <= g_dirty_max_x; x++) {
            uint32_t pidx = row_base + (uint32_t)x;
            const uint8_t *sub = &g_msaa_rgba[pidx * GPU3D_MSAA_SAMPLES * 4u];
            uint32_t sum_r = 0u, sum_g = 0u, sum_b = 0u, sum_a = 0u;
            int s;
            for (s = 0; s < GPU3D_MSAA_SAMPLES; s++) {
                uint32_t a = sub[s * 4 + 3];
                if (a > 0u) {
                    sum_r += (uint32_t)sub[s * 4 + 0] * a;
                    sum_g += (uint32_t)sub[s * 4 + 1] * a;
                    sum_b += (uint32_t)sub[s * 4 + 2] * a;
                    sum_a += a;
                }
            }
            uint8_t *dst = &g_fb_front[pidx * 4u];
            if (sum_a == 0u) {
                dst[0] = g_clear_r;
                dst[1] = g_clear_g;
                dst[2] = g_clear_b;
                dst[3] = g_clear_a;
            } else {
                /* Straight-alpha foreground RGB = alpha-weighted average of covered
                 * subsamples ONLY (never darkened by transparent clear plane);
                 * coverage alpha = average subsample alpha (0..255). */
                uint32_t half_a = sum_a >> 1;
                dst[0] = (uint8_t)((sum_r + half_a) / sum_a);
                dst[1] = (uint8_t)((sum_g + half_a) / sum_a);
                dst[2] = (uint8_t)((sum_b + half_a) / sum_a);
                dst[3] = (uint8_t)((sum_a + 2u) >> 2);
            }
        }
    }
}

/* ---- DS Texture Sampling ---- */

static inline int tex_wrap(int c, int size, int repeat, int flip) {
    if (!repeat) {
        if (c < 0) return 0;
        if (c >= size) return size - 1;
        return c;
    }
    if (flip) {
        int period = size << 1;
        int m = c & (period - 1);
        return (m >= size) ? (period - 1 - m) : m;
    }
    return c & (size - 1);
}

static inline uint16_t read_tex_pltt16(uint32_t byte_off) {
    if (byte_off + 1u >= NDS_TEX_PLTT_SIZE) {
        return 0;
    }
    return (uint16_t)g_nds_tex_pltt[byte_off] | ((uint16_t)g_nds_tex_pltt[byte_off + 1u] << 8);
}

static void sample_ds_texture(float u, float v, uint8_t *out_r, uint8_t *out_g, uint8_t *out_b, uint8_t *out_a) {
    uint32_t fmt = (g_tex_param >> 26) & 7u;
    if (fmt == 0u) {
        *out_r = 255; *out_g = 255; *out_b = 255; *out_a = 255;
        return;
    }
    int w = 8 << ((g_tex_param >> 20) & 7u);
    int h = 8 << ((g_tex_param >> 23) & 7u);
    int rep_s = (int)((g_tex_param >> 16) & 1u);
    int rep_t = (int)((g_tex_param >> 17) & 1u);
    int flp_s = (int)((g_tex_param >> 18) & 1u);
    int flp_t = (int)((g_tex_param >> 19) & 1u);
    int col0_trans = (int)((g_tex_param >> 29) & 1u);
    uint32_t tex_addr = (g_tex_param & 0xFFFFu) << 3;
    uint32_t pltt_addr = (fmt == 2u) ? (g_pltt_base << 3) : (g_pltt_base << 4);

    int tx = tex_wrap((int)floorf(u), w, rep_s, flp_s);
    int ty = tex_wrap((int)floorf(v), h, rep_t, flp_t);
    uint32_t pidx = (uint32_t)(ty * w + tx);
    uint16_t rgb555 = 0x7FFFu;
    uint8_t a8 = 255;

    switch (fmt) {
        case 1u: { /* A3I5 */
            uint32_t off = (tex_addr + pidx) & (NDS_TEX_VRAM_SIZE - 1u);
            uint8_t val = g_nds_tex_vram[off];
            uint32_t ci = val & 0x1Fu;
            uint32_t a3 = (val >> 5) & 7u;
            rgb555 = read_tex_pltt16(pltt_addr + ci * 2u);
            a8 = (uint8_t)((a3 * 255u) / 7u);
            break;
        }
        case 2u: { /* 4-color (2bpp) */
            uint32_t off = (tex_addr + (pidx >> 2)) & (NDS_TEX_VRAM_SIZE - 1u);
            uint32_t ci = (g_nds_tex_vram[off] >> ((pidx & 3u) * 2u)) & 3u;
            if (col0_trans && ci == 0u) { a8 = 0; break; }
            rgb555 = read_tex_pltt16(pltt_addr + ci * 2u);
            break;
        }
        case 3u: { /* 16-color (4bpp) */
            uint32_t off = (tex_addr + (pidx >> 1)) & (NDS_TEX_VRAM_SIZE - 1u);
            uint32_t ci = (pidx & 1u) ? (uint32_t)(g_nds_tex_vram[off] >> 4) : (uint32_t)(g_nds_tex_vram[off] & 0xFu);
            if (col0_trans && ci == 0u) { a8 = 0; break; }
            rgb555 = read_tex_pltt16(pltt_addr + ci * 2u);
            break;
        }
        case 4u: { /* 256-color (8bpp) */
            uint32_t off = (tex_addr + pidx) & (NDS_TEX_VRAM_SIZE - 1u);
            uint32_t ci = g_nds_tex_vram[off];
            if (col0_trans && ci == 0u) { a8 = 0; break; }
            rgb555 = read_tex_pltt16(pltt_addr + ci * 2u);
            break;
        }
        case 6u: { /* A5I3 */
            uint32_t off = (tex_addr + pidx) & (NDS_TEX_VRAM_SIZE - 1u);
            uint8_t val = g_nds_tex_vram[off];
            uint32_t ci = val & 7u;
            uint32_t a5 = (val >> 3) & 0x1Fu;
            rgb555 = read_tex_pltt16(pltt_addr + ci * 2u);
            a8 = c5to8(a5);
            break;
        }
        case 7u: { /* Direct 16-bit */
            uint32_t off = (tex_addr + pidx * 2u) & (NDS_TEX_VRAM_SIZE - 2u);
            rgb555 = (uint16_t)g_nds_tex_vram[off] | ((uint16_t)g_nds_tex_vram[off + 1u] << 8);
            a8 = (rgb555 & 0x8000u) ? 255 : 0;
            break;
        }
        default:
            /* 4x4 compressed (fmt == 5) fallback white */
            rgb555 = 0x7FFFu;
            a8 = 255;
            break;
    }

    *out_r = c5to8(rgb555 & 31u);
    *out_g = c5to8((rgb555 >> 5) & 31u);
    *out_b = c5to8((rgb555 >> 10) & 31u);
    *out_a = a8;
}

/* ---- Triangle Clipping & Rasterization ---- */

static inline ClipVert lerp_vert(const ClipVert *a, const ClipVert *b, float t) {
    ClipVert o;
    o.cx = a->cx + (b->cx - a->cx) * t;
    o.cy = a->cy + (b->cy - a->cy) * t;
    o.cz = a->cz + (b->cz - a->cz) * t;
    o.cw = a->cw + (b->cw - a->cw) * t;
    o.r  = a->r  + (b->r  - a->r)  * t;
    o.g  = a->g  + (b->g  - a->g)  * t;
    o.b  = a->b  + (b->b  - a->b)  * t;
    o.u  = a->u  + (b->u  - a->u)  * t;
    o.v  = a->v  + (b->v  - a->v)  * t;
    return o;
}

static void rasterize_clipped_tri(const ClipVert *v0, const ClipVert *v1, const ClipVert *v2) {
    float inv_w0 = 1.0f / v0->cw;
    float inv_w1 = 1.0f / v1->cw;
    float inv_w2 = 1.0f / v2->cw;

    float vp_w = (float)(g_vp_x2 - g_vp_x1 + 1);
    float vp_h = (float)(g_vp_y2 - g_vp_y1 + 1);
    float vp_top = (float)(191 - g_vp_y2);

    float x0 = (float)g_vp_x1 + (v0->cx * inv_w0 + 1.0f) * 0.5f * vp_w;
    float y0 = vp_top         + (1.0f - v0->cy * inv_w0) * 0.5f * vp_h;
    float z0 = (v0->cz * inv_w0 * 0.5f + 0.5f) * 16777215.0f;

    float x1 = (float)g_vp_x1 + (v1->cx * inv_w1 + 1.0f) * 0.5f * vp_w;
    float y1 = vp_top         + (1.0f - v1->cy * inv_w1) * 0.5f * vp_h;
    float z1 = (v1->cz * inv_w1 * 0.5f + 0.5f) * 16777215.0f;

    float x2 = (float)g_vp_x1 + (v2->cx * inv_w2 + 1.0f) * 0.5f * vp_w;
    float y2 = vp_top         + (1.0f - v2->cy * inv_w2) * 0.5f * vp_h;
    float z2 = (v2->cz * inv_w2 * 0.5f + 0.5f) * 16777215.0f;

    /* Screen-space signed area (y-down): negative = CCW in NDC (front face, bit 7), positive = back face (bit 6) */
    float area = (x1 - x0) * (y2 - y0) - (y1 - y0) * (x2 - x0);
    if (area == 0.0f) {
        return;
    }
    if (area < 0.0f) {
        if ((g_active_poly_attr & 0x80u) == 0u) return;
    } else {
        if ((g_active_poly_attr & 0x40u) == 0u) return;
    }

    int min_x = (int)floorf(fminf(x0, fminf(x1, x2)));
    int max_x = (int)ceilf(fmaxf(x0, fmaxf(x1, x2)));
    int min_y = (int)floorf(fminf(y0, fminf(y1, y2)));
    int max_y = (int)ceilf(fmaxf(y0, fmaxf(y1, y2)));

    if (min_x < g_vp_x1) min_x = g_vp_x1;
    if (max_x > g_vp_x2) max_x = g_vp_x2;
    int top_i = 191 - g_vp_y2;
    int bot_i = 191 - g_vp_y1;
    if (min_y < top_i) min_y = top_i;
    if (max_y > bot_i) max_y = bot_i;
    if (min_x < 0) min_x = 0;
    if (max_x >= GPU3D_WIDTH) max_x = GPU3D_WIDTH - 1;
    if (min_y < 0) min_y = 0;
    if (max_y >= GPU3D_HEIGHT) max_y = GPU3D_HEIGHT - 1;
    if (min_x > max_x || min_y > max_y) {
        return;
    }

    g_tri_count_cur++;

    float inv_area = 1.0f / area;
    float e0_dx = y1 - y2, e0_dy = x2 - x1;
    float e1_dx = y2 - y0, e1_dy = x0 - x2;
    float e2_dx = y0 - y1, e2_dy = x1 - x0;

    int has_tex = (((g_tex_param >> 26) & 7u) != 0u);
    uint32_t poly_mode = (g_active_poly_attr >> 4) & 3u;
    uint32_t poly_a5 = (g_active_poly_attr >> 16) & 0x1Fu;
    uint8_t  poly_a8 = (poly_a5 == 0u) ? 255u : c5to8(poly_a5); /* alpha 0 = wireframe on DS; render opaque fallback */
    int      equal_depth = (int)((g_active_poly_attr >> 14) & 1u);

    float u0w = v0->u * inv_w0, v0w = v0->v * inv_w0;
    float u1w = v1->u * inv_w1, v1w = v1->v * inv_w1;
    float u2w = v2->u * inv_w2, v2w = v2->v * inv_w2;

    float r0 = v0->r * 255.0f, g0 = v0->g * 255.0f, b0 = v0->b * 255.0f;
    float r1 = v1->r * 255.0f, g1 = v1->g * 255.0f, b1 = v1->b * 255.0f;
    float r2 = v2->r * 255.0f, g2 = v2->g * 255.0f, b2 = v2->b * 255.0f;

    if (is_aa_enabled()) {
        /* Authentic 256x192 DS Edge Anti-Aliasing via 4x RGSS centroid MSAA:
         * crack-free internal triangle seams + straight-alpha outer silhouettes. */
        if (!g_msaa_full_cleared) {
            uint32_t clear_px = (uint32_t)g_clear_r | ((uint32_t)g_clear_g << 8)
                              | ((uint32_t)g_clear_b << 16) | ((uint32_t)g_clear_a << 24);
            clear_msaa_rect(0, GPU3D_WIDTH - 1, 0, GPU3D_HEIGHT - 1, clear_px, g_clear_depth);
            g_msaa_cleared_rgba = clear_px;
            g_msaa_cleared_depth = g_clear_depth;
            g_msaa_full_cleared = 1;
        }
        g_aa_used_frame = 1;
        if (min_x < g_dirty_min_x) g_dirty_min_x = min_x;
        if (max_x > g_dirty_max_x) g_dirty_max_x = max_x;
        if (min_y < g_dirty_min_y) g_dirty_min_y = min_y;
        if (max_y > g_dirty_max_y) g_dirty_max_y = max_y;

        float off_w0[GPU3D_MSAA_SAMPLES], off_w1[GPU3D_MSAA_SAMPLES], off_w2[GPU3D_MSAA_SAMPLES];
        int s;
        for (s = 0; s < GPU3D_MSAA_SAMPLES; s++) {
            off_w0[s] = kRgssOffX[s] * e0_dx + kRgssOffY[s] * e0_dy;
            off_w1[s] = kRgssOffX[s] * e1_dx + kRgssOffY[s] * e1_dy;
            off_w2[s] = kRgssOffX[s] * e2_dx + kRgssOffY[s] * e2_dy;
        }

        int y, x;
        for (y = min_y; y <= max_y; y++) {
            float py = (float)y + 0.5f;
            float px0 = (float)min_x + 0.5f;
            float w0 = (px0 - x1) * e0_dx + (py - y1) * e0_dy;
            float w1 = (px0 - x2) * e1_dx + (py - y2) * e1_dy;
            float w2 = (px0 - x0) * e2_dx + (py - y0) * e2_dy;
            int row_off = y * GPU3D_WIDTH;

            for (x = min_x; x <= max_x; x++, w0 += e0_dx, w1 += e1_dx, w2 += e2_dx) {
                uint32_t cov_mask = 0u;
                int first_s = -1;
                float sw0[GPU3D_MSAA_SAMPLES], sw1[GPU3D_MSAA_SAMPLES];

                if (area < 0.0f) {
                    for (s = 0; s < GPU3D_MSAA_SAMPLES; s++) {
                        float t0 = w0 + off_w0[s];
                        float t1 = w1 + off_w1[s];
                        float t2 = w2 + off_w2[s];
                        if (t0 <= 0.0f && t1 <= 0.0f && t2 <= 0.0f) {
                            cov_mask |= (1u << s);
                            sw0[s] = t0;
                            sw1[s] = t1;
                            if (first_s < 0) first_s = s;
                        }
                    }
                } else {
                    for (s = 0; s < GPU3D_MSAA_SAMPLES; s++) {
                        float t0 = w0 + off_w0[s];
                        float t1 = w1 + off_w1[s];
                        float t2 = w2 + off_w2[s];
                        if (t0 >= 0.0f && t1 >= 0.0f && t2 >= 0.0f) {
                            cov_mask |= (1u << s);
                            sw0[s] = t0;
                            sw1[s] = t1;
                            if (first_s < 0) first_s = s;
                        }
                    }
                }

                if (cov_mask == 0u) {
                    continue;
                }

                /* Centroid shading: evaluate color at an interior covered sample (no extrapolation) */
                float cb0 = sw0[first_s] * inv_area;
                float cb1 = sw1[first_s] * inv_area;
                float cb2 = 1.0f - cb0 - cb1;

                float fr = cb0 * r0 + cb1 * r1 + cb2 * r2;
                float fg = cb0 * g0 + cb1 * g1 + cb2 * g2;
                float fb = cb0 * b0 + cb1 * b1 + cb2 * b2;
                uint8_t out_r = (uint8_t)(fr < 0.0f ? 0.0f : (fr > 255.0f ? 255.0f : fr));
                uint8_t out_g = (uint8_t)(fg < 0.0f ? 0.0f : (fg > 255.0f ? 255.0f : fg));
                uint8_t out_b = (uint8_t)(fb < 0.0f ? 0.0f : (fb > 255.0f ? 255.0f : fb));
                uint8_t out_a = poly_a8;

                if (has_tex) {
                    float iw = cb0 * inv_w0 + cb1 * inv_w1 + cb2 * inv_w2;
                    float u = (cb0 * u0w + cb1 * u1w + cb2 * u2w) / iw;
                    float v = (cb0 * v0w + cb1 * v1w + cb2 * v2w) / iw;
                    uint8_t tr, tg, tb, ta;
                    sample_ds_texture(u, v, &tr, &tg, &tb, &ta);
                    if (ta == 0u) continue;
                    if (poly_mode == 1u) {
                        out_r = (uint8_t)(((uint32_t)tr * ta + (uint32_t)out_r * (255u - ta)) / 255u);
                        out_g = (uint8_t)(((uint32_t)tg * ta + (uint32_t)out_g * (255u - ta)) / 255u);
                        out_b = (uint8_t)(((uint32_t)tb * ta + (uint32_t)out_b * (255u - ta)) / 255u);
                    } else {
                        out_r = (uint8_t)(((uint32_t)out_r * tr) / 255u);
                        out_g = (uint8_t)(((uint32_t)out_g * tg) / 255u);
                        out_b = (uint8_t)(((uint32_t)out_b * tb) / 255u);
                        out_a = (uint8_t)(((uint32_t)out_a * ta) / 255u);
                    }
                    if (out_a == 0u) continue;
                }

                uint32_t sbase = (uint32_t)(row_off + x) * GPU3D_MSAA_SAMPLES;
                for (s = 0; s < GPU3D_MSAA_SAMPLES; s++) {
                    if ((cov_mask & (1u << s)) == 0u) continue;
                    float sb0 = sw0[s] * inv_area;
                    float sb1 = sw1[s] * inv_area;
                    float sb2 = 1.0f - sb0 - sb1;
                    float zf = sb0 * z0 + sb1 * z1 + sb2 * z2;
                    if (zf < 0.0f) zf = 0.0f;
                    if (zf > 16777215.0f) zf = 16777215.0f;
                    uint32_t z24 = (uint32_t)zf;
                    uint32_t sidx = sbase + (uint32_t)s;

                    if (equal_depth) {
                        if (z24 != g_msaa_depth[sidx]) continue;
                    } else {
                        if (z24 >= g_msaa_depth[sidx]) continue;
                    }

                    uint8_t *dst = &g_msaa_rgba[sidx * 4u];
                    if (out_a == 255u || dst[3] == 0u) {
                        dst[0] = out_r;
                        dst[1] = out_g;
                        dst[2] = out_b;
                        dst[3] = out_a;
                        g_msaa_depth[sidx] = z24;
                    } else {
                        uint32_t a = out_a;
                        uint32_t ia = 255u - a;
                        dst[0] = (uint8_t)((out_r * a + dst[0] * ia + 127u) / 255u);
                        dst[1] = (uint8_t)((out_g * a + dst[1] * ia + 127u) / 255u);
                        dst[2] = (uint8_t)((out_b * a + dst[2] * ia + 127u) / 255u);
                        uint32_t na = a + ((uint32_t)dst[3] * ia + 127u) / 255u;
                        dst[3] = (uint8_t)(na > 255u ? 255u : na);
                        if (g_active_poly_attr & (1u << 11)) {
                            g_msaa_depth[sidx] = z24;
                        }
                    }
                }
            }
        }
        return;
    }

    int y, x;
    for (y = min_y; y <= max_y; y++) {
        float py = (float)y + 0.5f;
        float px0 = (float)min_x + 0.5f;
        float w0 = (px0 - x1) * e0_dx + (py - y1) * e0_dy;
        float w1 = (px0 - x2) * e1_dx + (py - y2) * e1_dy;
        float w2 = (px0 - x0) * e2_dx + (py - y0) * e2_dy;
        int row_off = y * GPU3D_WIDTH;

        for (x = min_x; x <= max_x; x++, w0 += e0_dx, w1 += e1_dx, w2 += e2_dx) {
            if (area < 0.0f) {
                if (w0 > 0.0f || w1 > 0.0f || w2 > 0.0f) continue;
            } else {
                if (w0 < 0.0f || w1 < 0.0f || w2 < 0.0f) continue;
            }

            float b_0 = w0 * inv_area;
            float b_1 = w1 * inv_area;
            float b_2 = 1.0f - b_0 - b_1;

            float zf = b_0 * z0 + b_1 * z1 + b_2 * z2;
            if (zf < 0.0f) zf = 0.0f;
            if (zf > 16777215.0f) zf = 16777215.0f;
            uint32_t z24 = (uint32_t)zf;

            int pidx = row_off + x;
            if (equal_depth) {
                if (z24 != g_depth_back[pidx]) continue;
            } else {
                if (z24 >= g_depth_back[pidx]) continue;
            }

            float fr = b_0 * r0 + b_1 * r1 + b_2 * r2;
            float fg = b_0 * g0 + b_1 * g1 + b_2 * g2;
            float fb = b_0 * b0 + b_1 * b1 + b_2 * b2;
            uint8_t out_r = (uint8_t)(fr < 0.0f ? 0.0f : (fr > 255.0f ? 255.0f : fr));
            uint8_t out_g = (uint8_t)(fg < 0.0f ? 0.0f : (fg > 255.0f ? 255.0f : fg));
            uint8_t out_b = (uint8_t)(fb < 0.0f ? 0.0f : (fb > 255.0f ? 255.0f : fb));
            uint8_t out_a = poly_a8;

            if (has_tex) {
                float iw = b_0 * inv_w0 + b_1 * inv_w1 + b_2 * inv_w2;
                float u = (b_0 * u0w + b_1 * u1w + b_2 * u2w) / iw;
                float v = (b_0 * v0w + b_1 * v1w + b_2 * v2w) / iw;
                uint8_t tr, tg, tb, ta;
                sample_ds_texture(u, v, &tr, &tg, &tb, &ta);
                if (ta == 0u) {
                    continue;
                }
                if (poly_mode == 1u) { /* DECAL */
                    out_r = (uint8_t)(((uint32_t)tr * ta + (uint32_t)out_r * (255u - ta)) / 255u);
                    out_g = (uint8_t)(((uint32_t)tg * ta + (uint32_t)out_g * (255u - ta)) / 255u);
                    out_b = (uint8_t)(((uint32_t)tb * ta + (uint32_t)out_b * (255u - ta)) / 255u);
                } else { /* MODULATION / TOON */
                    out_r = (uint8_t)(((uint32_t)out_r * tr) / 255u);
                    out_g = (uint8_t)(((uint32_t)out_g * tg) / 255u);
                    out_b = (uint8_t)(((uint32_t)out_b * tb) / 255u);
                    out_a = (uint8_t)(((uint32_t)out_a * ta) / 255u);
                }
                if (out_a == 0u) {
                    continue;
                }
            }

            uint8_t *dst = &g_fb_back[pidx * 4];
            if (out_a == 255u || dst[3] == 0u) {
                dst[0] = out_r;
                dst[1] = out_g;
                dst[2] = out_b;
                dst[3] = out_a;
                g_depth_back[pidx] = z24;
            } else {
                uint32_t a = out_a;
                uint32_t ia = 255u - a;
                dst[0] = (uint8_t)((out_r * a + dst[0] * ia) / 255u);
                dst[1] = (uint8_t)((out_g * a + dst[1] * ia) / 255u);
                dst[2] = (uint8_t)((out_b * a + dst[2] * ia) / 255u);
                uint32_t na = a + ((uint32_t)dst[3] * ia) / 255u;
                dst[3] = (uint8_t)(na > 255u ? 255u : na);
                if (g_active_poly_attr & (1u << 11)) {
                    g_depth_back[pidx] = z24;
                }
            }
        }
    }
}

static void submit_triangle(const ClipVert *v0, const ClipVert *v1, const ClipVert *v2) {
    /* Clip against near plane: cz + cw >= 0 (and cw > 1e-5) */
    ClipVert in[3] = { *v0, *v1, *v2 };
    ClipVert out[4];
    int out_cnt = 0;
    int i;

    for (i = 0; i < 3; i++) {
        const ClipVert *a = &in[i];
        const ClipVert *b = &in[(i + 1) % 3];
        float da = a->cz + a->cw;
        float db = b->cz + b->cw;
        int ina = (da >= 0.0f && a->cw > 1e-5f);
        int inb = (db >= 0.0f && b->cw > 1e-5f);
        if (ina) {
            if (out_cnt < 4) out[out_cnt++] = *a;
            if (!inb) {
                float denom = da - db;
                if (fabsf(denom) > 1e-7f) {
                    float t = da / denom;
                    if (out_cnt < 4) out[out_cnt++] = lerp_vert(a, b, t);
                }
            }
        } else if (inb) {
            float denom = da - db;
            if (fabsf(denom) > 1e-7f) {
                float t = da / denom;
                if (out_cnt < 4) out[out_cnt++] = lerp_vert(a, b, t);
            }
        }
    }

    if (out_cnt >= 3) {
        rasterize_clipped_tri(&out[0], &out[1], &out[2]);
        if (out_cnt == 4) {
            rasterize_clipped_tri(&out[0], &out[2], &out[3]);
        }
    }
}

static void emit_vertex(void) {
    if (!g_in_begin) {
        return;
    }
    float x = fx32_to_f(g_vtx_x);
    float y = fx32_to_f(g_vtx_y);
    float z = fx32_to_f(g_vtx_z);

    /* v_eye = [x, y, z, 1] * M_pos */
    float ex = x * g_mtx_pos.m[0][0] + y * g_mtx_pos.m[1][0] + z * g_mtx_pos.m[2][0] + g_mtx_pos.m[3][0];
    float ey = x * g_mtx_pos.m[0][1] + y * g_mtx_pos.m[1][1] + z * g_mtx_pos.m[2][1] + g_mtx_pos.m[3][1];
    float ez = x * g_mtx_pos.m[0][2] + y * g_mtx_pos.m[1][2] + z * g_mtx_pos.m[2][2] + g_mtx_pos.m[3][2];
    float ew = x * g_mtx_pos.m[0][3] + y * g_mtx_pos.m[1][3] + z * g_mtx_pos.m[2][3] + g_mtx_pos.m[3][3];

    /* v_clip = v_eye * M_proj */
    ClipVert v;
    v.cx = ex * g_mtx_proj.m[0][0] + ey * g_mtx_proj.m[1][0] + ez * g_mtx_proj.m[2][0] + ew * g_mtx_proj.m[3][0];
    v.cy = ex * g_mtx_proj.m[0][1] + ey * g_mtx_proj.m[1][1] + ez * g_mtx_proj.m[2][1] + ew * g_mtx_proj.m[3][1];
    v.cz = ex * g_mtx_proj.m[0][2] + ey * g_mtx_proj.m[1][2] + ez * g_mtx_proj.m[2][2] + ew * g_mtx_proj.m[3][2];
    v.cw = ex * g_mtx_proj.m[0][3] + ey * g_mtx_proj.m[1][3] + ez * g_mtx_proj.m[2][3] + ew * g_mtx_proj.m[3][3];
    v.r = g_cur_r;
    v.g = g_cur_g;
    v.b = g_cur_b;
    v.u = g_cur_u;
    v.v = g_cur_v;

    g_back_dirty = 1;

    switch (g_prim_type) {
        case 0u: /* TRIANGLES */
            g_vbuf[g_vbuf_cnt++] = v;
            if (g_vbuf_cnt == 3) {
                submit_triangle(&g_vbuf[0], &g_vbuf[1], &g_vbuf[2]);
                g_vbuf_cnt = 0;
            }
            break;
        case 1u: /* QUADS */
            g_vbuf[g_vbuf_cnt++] = v;
            if (g_vbuf_cnt == 4) {
                submit_triangle(&g_vbuf[0], &g_vbuf[1], &g_vbuf[2]);
                submit_triangle(&g_vbuf[0], &g_vbuf[2], &g_vbuf[3]);
                g_vbuf_cnt = 0;
            }
            break;
        case 2u: /* TRIANGLE_STRIP */
            if (g_vbuf_cnt < 2) {
                g_vbuf[g_vbuf_cnt++] = v;
            } else {
                if ((g_strip_parity & 1) == 0) {
                    submit_triangle(&g_vbuf[0], &g_vbuf[1], &v);
                } else {
                    submit_triangle(&g_vbuf[1], &g_vbuf[0], &v);
                }
                g_vbuf[0] = g_vbuf[1];
                g_vbuf[1] = v;
                g_strip_parity++;
            }
            break;
        case 3u: /* QUAD_STRIP */
            if (g_vbuf_cnt < 3) {
                g_vbuf[g_vbuf_cnt++] = v;
            } else {
                submit_triangle(&g_vbuf[0], &g_vbuf[1], &v);
                submit_triangle(&g_vbuf[0], &v, &g_vbuf[2]);
                g_vbuf[0] = g_vbuf[2];
                g_vbuf[1] = v;
                g_vbuf_cnt = 2;
            }
            break;
    }
}

/* ---- GX Command Dispatcher ---- */

static uint32_t gx_cmd_param_count(uint8_t cmd) {
    switch (cmd) {
        case 0x00: case 0x11: case 0x15: case 0x41: return 0u;
        case 0x10: case 0x12: case 0x13: case 0x14:
        case 0x20: case 0x21: case 0x22: case 0x24:
        case 0x25: case 0x26: case 0x27: case 0x28:
        case 0x29: case 0x2A: case 0x2B:
        case 0x30: case 0x31: case 0x32: case 0x33:
        case 0x40: case 0x50: case 0x60: case 0x72: return 1u;
        case 0x23: case 0x71: return 2u;
        case 0x1B: case 0x1C: case 0x70: return 3u;
        case 0x1A: return 9u;
        case 0x17: case 0x19: return 12u;
        case 0x16: case 0x18: return 16u;
        case 0x34: return 32u;
        default: return 0u;
    }
}

void gpu3d_exec_cmd(uint8_t cmd, const uint32_t *p, uint32_t n) {
    switch (cmd) {
        case 0x00: /* NOP */
            break;

        case 0x10: /* MTX_MODE */
            if (n >= 1u) g_mtx_mode = (int)(p[0] & 3u);
            break;

        case 0x11: /* MTX_PUSH */
            if (g_mtx_mode == 0) {
                g_stack_proj[g_sp_proj & 1] = g_mtx_proj;
                g_sp_proj = (g_sp_proj + 1) & 1;
            } else if (g_mtx_mode == 1 || g_mtx_mode == 2) {
                g_stack_pos[g_sp_pos & 31] = g_mtx_pos;
                g_stack_vec[g_sp_pos & 31] = g_mtx_vec;
                g_sp_pos = (g_sp_pos + 1) & 31;
            }
            break;

        case 0x12: /* MTX_POP */
            if (n >= 1u) {
                int32_t off = (int32_t)(p[0] & 0x3Fu);
                if (off & 0x20) off |= ~0x3F;
                if (g_mtx_mode == 0) {
                    g_sp_proj = (g_sp_proj - 1) & 1;
                    g_mtx_proj = g_stack_proj[g_sp_proj];
                } else if (g_mtx_mode == 1 || g_mtx_mode == 2) {
                    g_sp_pos = (g_sp_pos - off) & 31;
                    g_mtx_pos = g_stack_pos[g_sp_pos];
                    g_mtx_vec = g_stack_vec[g_sp_pos];
                }
            }
            break;

        case 0x13: /* MTX_STORE */
            if (n >= 1u) {
                uint32_t idx = p[0] & 31u;
                if (g_mtx_mode == 0) {
                    g_stack_proj[0] = g_mtx_proj;
                } else if (g_mtx_mode == 1 || g_mtx_mode == 2) {
                    g_stack_pos[idx] = g_mtx_pos;
                    g_stack_vec[idx] = g_mtx_vec;
                }
            }
            break;

        case 0x14: /* MTX_RESTORE */
            if (n >= 1u) {
                uint32_t idx = p[0] & 31u;
                if (g_mtx_mode == 0) {
                    g_mtx_proj = g_stack_proj[0];
                } else if (g_mtx_mode == 1 || g_mtx_mode == 2) {
                    g_mtx_pos = g_stack_pos[idx];
                    g_mtx_vec = g_stack_vec[idx];
                }
            }
            break;

        case 0x15: /* MTX_IDENTITY */
            if (g_mtx_mode == 0) mtx_identity(&g_mtx_proj);
            else if (g_mtx_mode == 1) mtx_identity(&g_mtx_pos);
            else if (g_mtx_mode == 2) { mtx_identity(&g_mtx_pos); mtx_identity(&g_mtx_vec); }
            else mtx_identity(&g_mtx_tex);
            break;

        case 0x16: /* MTX_LOAD_4x4 */
            if (n >= 16u) {
                Mtx44 m;
                int i;
                for (i = 0; i < 16; i++) m.m[i >> 2][i & 3] = fx32_to_f((int32_t)p[i]);
                if (g_mtx_mode == 0) g_mtx_proj = m;
                else if (g_mtx_mode == 1) g_mtx_pos = m;
                else if (g_mtx_mode == 2) { g_mtx_pos = m; g_mtx_vec = m; }
                else g_mtx_tex = m;
            }
            break;

        case 0x17: /* MTX_LOAD_4x3 */
            if (n >= 12u) {
                Mtx44 m;
                int r;
                mtx_identity(&m);
                for (r = 0; r < 4; r++) {
                    m.m[r][0] = fx32_to_f((int32_t)p[r * 3 + 0]);
                    m.m[r][1] = fx32_to_f((int32_t)p[r * 3 + 1]);
                    m.m[r][2] = fx32_to_f((int32_t)p[r * 3 + 2]);
                }
                if (g_mtx_mode == 0) g_mtx_proj = m;
                else if (g_mtx_mode == 1) g_mtx_pos = m;
                else if (g_mtx_mode == 2) { g_mtx_pos = m; g_mtx_vec = m; }
                else g_mtx_tex = m;
            }
            break;

        case 0x18: /* MTX_MULT_4x4 */
            if (n >= 16u) {
                Mtx44 m;
                int i;
                for (i = 0; i < 16; i++) m.m[i >> 2][i & 3] = fx32_to_f((int32_t)p[i]);
                if (g_mtx_mode == 0) mtx_mul(&g_mtx_proj, &m, &g_mtx_proj);
                else if (g_mtx_mode == 1) mtx_mul(&g_mtx_pos, &m, &g_mtx_pos);
                else if (g_mtx_mode == 2) {
                    mtx_mul(&g_mtx_pos, &m, &g_mtx_pos);
                    mtx_mul_vec33(&g_mtx_vec, &m, &g_mtx_vec);
                } else mtx_mul(&g_mtx_tex, &m, &g_mtx_tex);
            }
            break;

        case 0x19: /* MTX_MULT_4x3 */
            if (n >= 12u) {
                Mtx44 m;
                int r;
                mtx_identity(&m);
                for (r = 0; r < 4; r++) {
                    m.m[r][0] = fx32_to_f((int32_t)p[r * 3 + 0]);
                    m.m[r][1] = fx32_to_f((int32_t)p[r * 3 + 1]);
                    m.m[r][2] = fx32_to_f((int32_t)p[r * 3 + 2]);
                }
                if (g_mtx_mode == 0) mtx_mul(&g_mtx_proj, &m, &g_mtx_proj);
                else if (g_mtx_mode == 1) mtx_mul(&g_mtx_pos, &m, &g_mtx_pos);
                else if (g_mtx_mode == 2) {
                    mtx_mul(&g_mtx_pos, &m, &g_mtx_pos);
                    mtx_mul_vec33(&g_mtx_vec, &m, &g_mtx_vec);
                } else mtx_mul(&g_mtx_tex, &m, &g_mtx_tex);
            }
            break;

        case 0x1A: /* MTX_MULT_3x3 */
            if (n >= 9u) {
                Mtx44 m;
                int r;
                mtx_identity(&m);
                for (r = 0; r < 3; r++) {
                    m.m[r][0] = fx32_to_f((int32_t)p[r * 3 + 0]);
                    m.m[r][1] = fx32_to_f((int32_t)p[r * 3 + 1]);
                    m.m[r][2] = fx32_to_f((int32_t)p[r * 3 + 2]);
                }
                if (g_mtx_mode == 0) mtx_mul(&g_mtx_proj, &m, &g_mtx_proj);
                else if (g_mtx_mode == 1) mtx_mul(&g_mtx_pos, &m, &g_mtx_pos);
                else if (g_mtx_mode == 2) {
                    mtx_mul(&g_mtx_pos, &m, &g_mtx_pos);
                    mtx_mul_vec33(&g_mtx_vec, &m, &g_mtx_vec);
                } else mtx_mul(&g_mtx_tex, &m, &g_mtx_tex);
            }
            break;

        case 0x1B: /* MTX_SCALE (NOTE: on DS hardware, NEVER modifies Vector/Direction matrix!) */
            if (n >= 3u) {
                float sx = fx32_to_f((int32_t)p[0]);
                float sy = fx32_to_f((int32_t)p[1]);
                float sz = fx32_to_f((int32_t)p[2]);
                Mtx44 *t = (g_mtx_mode == 0) ? &g_mtx_proj : (g_mtx_mode == 3 ? &g_mtx_tex : &g_mtx_pos);
                int c;
                for (c = 0; c < 4; c++) {
                    t->m[0][c] *= sx;
                    t->m[1][c] *= sy;
                    t->m[2][c] *= sz;
                }
            }
            break;

        case 0x1C: /* MTX_TRANS */
            if (n >= 3u) {
                float tx = fx32_to_f((int32_t)p[0]);
                float ty = fx32_to_f((int32_t)p[1]);
                float tz = fx32_to_f((int32_t)p[2]);
                Mtx44 *t = (g_mtx_mode == 0) ? &g_mtx_proj : (g_mtx_mode == 3 ? &g_mtx_tex : &g_mtx_pos);
                int c;
                for (c = 0; c < 4; c++) {
                    t->m[3][c] += tx * t->m[0][c] + ty * t->m[1][c] + tz * t->m[2][c];
                }
            }
            break;

        case 0x20: /* COLOR */
            if (n >= 1u) {
                uint32_t c = p[0];
                g_cur_r = c5tof(c & 31u);
                g_cur_g = c5tof((c >> 5) & 31u);
                g_cur_b = c5tof((c >> 10) & 31u);
            }
            break;

        case 0x21: /* NORMAL */
            if (n >= 1u) {
                float nx = (float)sign_ext10(p[0]) * (1.0f / 512.0f);
                float ny = (float)sign_ext10(p[0] >> 10) * (1.0f / 512.0f);
                float nz = (float)sign_ext10(p[0] >> 20) * (1.0f / 512.0f);
                /* Transform normal by current 3x3 Direction matrix */
                float vx = nx * g_mtx_vec.m[0][0] + ny * g_mtx_vec.m[1][0] + nz * g_mtx_vec.m[2][0];
                float vy = nx * g_mtx_vec.m[0][1] + ny * g_mtx_vec.m[1][1] + nz * g_mtx_vec.m[2][1];
                float vz = nx * g_mtx_vec.m[0][2] + ny * g_mtx_vec.m[1][2] + nz * g_mtx_vec.m[2][2];

                /* DS hardware lighting uses active polygon's light enable mask (bits 0..3) */
                uint32_t light_mask = g_active_poly_attr & 0xFu;
                if (light_mask != 0u) {
                    float rr = g_emi_r, gg = g_emi_g, bb = g_emi_b;
                    int li;
                    for (li = 0; li < 4; li++) {
                        if (!(light_mask & (1u << li))) continue;
                        float lx = g_light_dir[li][0];
                        float ly = g_light_dir[li][1];
                        float lz = g_light_dir[li][2];
                        float diff = -(vx * lx + vy * ly + vz * lz);
                        if (diff < 0.0f) diff = 0.0f;
                        if (diff > 1.0f) diff = 1.0f;

                        /* DS Half-vector: H = (-L + (0,0,1)) / 2 */
                        float hx = -lx * 0.5f;
                        float hy = -ly * 0.5f;
                        float hz = (1.0f - lz) * 0.5f;
                        float spec = vx * hx + vy * hy + vz * hz;
                        if (spec < 0.0f) spec = 0.0f;
                        if (spec > 1.0f) spec = 1.0f;
                        spec = spec * spec;
                        if (g_use_shininess) {
                            int idx = (int)(spec * 127.0f);
                            if (idx < 0) idx = 0;
                            if (idx > 127) idx = 127;
                            spec = (float)g_shininess_lut[idx] * (1.0f / 255.0f);
                        }

                        rr += g_light_col[li][0] * (g_amb_r + g_dif_r * diff + g_spe_r * spec);
                        gg += g_light_col[li][1] * (g_amb_g + g_dif_g * diff + g_spe_g * spec);
                        bb += g_light_col[li][2] * (g_amb_b + g_dif_b * diff + g_spe_b * spec);
                    }
                    g_cur_r = clamp01(rr);
                    g_cur_g = clamp01(gg);
                    g_cur_b = clamp01(bb);
                }
            }
            break;

        case 0x22: /* TEXCOORD */
            if (n >= 1u) {
                int16_t s = (int16_t)(p[0] & 0xFFFFu);
                int16_t t = (int16_t)((p[0] >> 16) & 0xFFFFu);
                uint32_t mode = (g_tex_param >> 30) & 3u;
                float fs = (float)s * (1.0f / 16.0f);
                float ft = (float)t * (1.0f / 16.0f);
                if (mode == 1u) {
                    g_cur_u = fs * g_mtx_tex.m[0][0] + ft * g_mtx_tex.m[1][0] + g_mtx_tex.m[2][0] + g_mtx_tex.m[3][0];
                    g_cur_v = fs * g_mtx_tex.m[0][1] + ft * g_mtx_tex.m[1][1] + g_mtx_tex.m[2][1] + g_mtx_tex.m[3][1];
                } else {
                    g_cur_u = fs;
                    g_cur_v = ft;
                }
            }
            break;

        case 0x23: /* VTX_16 */
            if (n >= 2u) {
                g_vtx_x = (int16_t)(p[0] & 0xFFFFu);
                g_vtx_y = (int16_t)((p[0] >> 16) & 0xFFFFu);
                g_vtx_z = (int16_t)(p[1] & 0xFFFFu);
                emit_vertex();
            }
            break;

        case 0x24: /* VTX_10 */
            if (n >= 1u) {
                g_vtx_x = (int16_t)(sign_ext10(p[0]) << 6);
                g_vtx_y = (int16_t)(sign_ext10(p[0] >> 10) << 6);
                g_vtx_z = (int16_t)(sign_ext10(p[0] >> 20) << 6);
                emit_vertex();
            }
            break;

        case 0x25: /* VTX_XY */
            if (n >= 1u) {
                g_vtx_x = (int16_t)(p[0] & 0xFFFFu);
                g_vtx_y = (int16_t)((p[0] >> 16) & 0xFFFFu);
                emit_vertex();
            }
            break;

        case 0x26: /* VTX_XZ */
            if (n >= 1u) {
                g_vtx_x = (int16_t)(p[0] & 0xFFFFu);
                g_vtx_z = (int16_t)((p[0] >> 16) & 0xFFFFu);
                emit_vertex();
            }
            break;

        case 0x27: /* VTX_YZ */
            if (n >= 1u) {
                g_vtx_y = (int16_t)(p[0] & 0xFFFFu);
                g_vtx_z = (int16_t)((p[0] >> 16) & 0xFFFFu);
                emit_vertex();
            }
            break;

        case 0x28: /* VTX_DIFF */
            if (n >= 1u) {
                g_vtx_x = (int16_t)(g_vtx_x + sign_ext10(p[0]));
                g_vtx_y = (int16_t)(g_vtx_y + sign_ext10(p[0] >> 10));
                g_vtx_z = (int16_t)(g_vtx_z + sign_ext10(p[0] >> 20));
                emit_vertex();
            }
            break;

        case 0x29: /* POLYGON_ATTR */
            if (n >= 1u) g_pending_poly_attr = p[0];
            break;

        case 0x2A: /* TEXIMAGE_PARAM */
            if (n >= 1u) g_tex_param = p[0];
            break;

        case 0x2B: /* PLTT_BASE */
            if (n >= 1u) g_pltt_base = p[0] & 0x1FFFu;
            break;

        case 0x30: /* DIF_AMB */
            if (n >= 1u) {
                uint32_t v = p[0];
                g_dif_r = c5tof(v & 31u);
                g_dif_g = c5tof((v >> 5) & 31u);
                g_dif_b = c5tof((v >> 10) & 31u);
                g_amb_r = c5tof((v >> 16) & 31u);
                g_amb_g = c5tof((v >> 21) & 31u);
                g_amb_b = c5tof((v >> 26) & 31u);
                if (v & 0x8000u) {
                    g_cur_r = g_dif_r;
                    g_cur_g = g_dif_g;
                    g_cur_b = g_dif_b;
                }
            }
            break;

        case 0x31: /* SPE_EMI */
            if (n >= 1u) {
                uint32_t v = p[0];
                g_spe_r = c5tof(v & 31u);
                g_spe_g = c5tof((v >> 5) & 31u);
                g_spe_b = c5tof((v >> 10) & 31u);
                g_use_shininess = (int)((v >> 15) & 1u);
                g_emi_r = c5tof((v >> 16) & 31u);
                g_emi_g = c5tof((v >> 21) & 31u);
                g_emi_b = c5tof((v >> 26) & 31u);
            }
            break;

        case 0x32: /* LIGHT_VECTOR */
            if (n >= 1u) {
                uint32_t id = (p[0] >> 30) & 3u;
                float lx = (float)sign_ext10(p[0]) * (1.0f / 512.0f);
                float ly = (float)sign_ext10(p[0] >> 10) * (1.0f / 512.0f);
                float lz = (float)sign_ext10(p[0] >> 20) * (1.0f / 512.0f);
                /* Transform light vector by current 3x3 Direction matrix */
                g_light_dir[id][0] = lx * g_mtx_vec.m[0][0] + ly * g_mtx_vec.m[1][0] + lz * g_mtx_vec.m[2][0];
                g_light_dir[id][1] = lx * g_mtx_vec.m[0][1] + ly * g_mtx_vec.m[1][1] + lz * g_mtx_vec.m[2][1];
                g_light_dir[id][2] = lx * g_mtx_vec.m[0][2] + ly * g_mtx_vec.m[1][2] + lz * g_mtx_vec.m[2][2];
            }
            break;

        case 0x33: /* LIGHT_COLOR */
            if (n >= 1u) {
                uint32_t id = (p[0] >> 30) & 3u;
                g_light_col[id][0] = c5tof(p[0] & 31u);
                g_light_col[id][1] = c5tof((p[0] >> 5) & 31u);
                g_light_col[id][2] = c5tof((p[0] >> 10) & 31u);
            }
            break;

        case 0x34: /* SHININESS */
            if (n >= 32u) {
                gpu3d_set_shininess(p);
            }
            break;

        case 0x40: /* BEGIN_VTXS */
            if (n >= 1u) {
                g_in_begin = 1;
                g_prim_type = p[0] & 3u;
                g_active_poly_attr = g_pending_poly_attr;
                g_vbuf_cnt = 0;
                g_strip_parity = 0;
            }
            break;

        case 0x41: /* END_VTXS */
            g_in_begin = 0;
            g_vbuf_cnt = 0;
            break;

        case 0x50: /* SWAP_BUFFERS */
            gpu3d_swap_buffers();
            break;

        case 0x60: /* VIEWPORT */
            if (n >= 1u) {
                g_vp_x1 = (int)(p[0] & 0xFFu);
                g_vp_y1 = (int)((p[0] >> 8) & 0xFFu);
                g_vp_x2 = (int)((p[0] >> 16) & 0xFFu);
                g_vp_y2 = (int)((p[0] >> 24) & 0xFFu);
            }
            break;

        default:
            break;
    }
}

void gpu3d_exec_dl(const uint32_t *dl, uint32_t byte_len) {
    uint32_t total_words = byte_len >> 2;
    uint32_t pos = 0;
    if (!dl || total_words == 0u) {
        return;
    }
    while (pos < total_words) {
        uint32_t packed = dl[pos++];
        int k;
        for (k = 0; k < 4; k++) {
            uint8_t cmd = (uint8_t)((packed >> (k * 8)) & 0xFFu);
            uint32_t cnt = gx_cmd_param_count(cmd);
            if (cmd == 0u) {
                continue;
            }
            if (pos + cnt > total_words) {
                return;
            }
            gpu3d_exec_cmd(cmd, &dl[pos], cnt);
            pos += cnt;
        }
    }
}

/* ---- Public Lifecycle & Framebuffer API ---- */

void gpu3d_init(void) {
    int i;
    memset(g_fb_front, 0, sizeof(g_fb_front));
    memset(g_fb_back, 0, sizeof(g_fb_back));
    memset(g_msaa_rgba, 0, sizeof(g_msaa_rgba));
    g_clear_r = 0; g_clear_g = 0; g_clear_b = 0; g_clear_a = 0;
    g_clear_depth = 0x00FFFFFFu;
    g_msaa_cleared_rgba = 0u;
    g_msaa_cleared_depth = 0u;
    g_msaa_full_cleared = 0;
    g_aa_used_frame = 0;
    g_dirty_min_x = GPU3D_WIDTH; g_dirty_max_x = -1;
    g_dirty_min_y = GPU3D_HEIGHT; g_dirty_max_y = -1;
    g_hoffset = 0;
    g_back_dirty = 0;
    g_tri_count_cur = 0;
    g_tri_count_last = 0;
    g_vp_x1 = 0; g_vp_y1 = 0; g_vp_x2 = 255; g_vp_y2 = 191;
    g_use_shininess = 0;
    for (i = 0; i < 128; i++) {
        g_shininess_lut[i] = (uint8_t)((i * 255) / 127);
    }
    memset(g_light_dir, 0, sizeof(g_light_dir));
    memset(g_light_col, 0, sizeof(g_light_col));
    gpu3d_reset_mtx_stack();
    clear_backbuffer();
}

void gpu3d_reset_mtx_stack(void) {
    int i;
    g_mtx_mode = 0;
    g_sp_proj = 0;
    g_sp_pos = 0;
    mtx_identity(&g_mtx_proj);
    mtx_identity(&g_mtx_pos);
    mtx_identity(&g_mtx_vec);
    mtx_identity(&g_mtx_tex);
    for (i = 0; i < 2; i++) mtx_identity(&g_stack_proj[i]);
    for (i = 0; i < 32; i++) {
        mtx_identity(&g_stack_pos[i]);
        mtx_identity(&g_stack_vec[i]);
    }
}

void gpu3d_reset(void) {
    g_in_begin = 0;
    g_vbuf_cnt = 0;
    g_strip_parity = 0;
    g_tex_param = 0;
    g_pltt_base = 0;
    clear_backbuffer();
}

void gpu3d_set_clear_color(uint16_t rgb555, uint8_t alpha5, uint16_t depth15, uint8_t poly_id, int fog) {
    (void)poly_id; (void)fog;
    g_clear_r = c5to8(rgb555 & 31u);
    g_clear_g = c5to8((rgb555 >> 5) & 31u);
    g_clear_b = c5to8((rgb555 >> 10) & 31u);
    g_clear_a = (alpha5 == 0u) ? 0u : c5to8(alpha5 & 31u);
    g_clear_depth = ((uint32_t)(depth15 & 0x7FFFu) << 9) | 0x1FFu;
}

void gpu3d_set_hoffset(int32_t offset) {
    g_hoffset = offset;
}

int32_t gpu3d_get_hoffset(void) {
    return g_hoffset;
}

void gpu3d_set_shininess(const uint32_t *table32) {
    if (table32) {
        memcpy(g_shininess_lut, table32, 128);
    }
}

void gpu3d_swap_buffers(void) {
    if (g_aa_used_frame) {
        resolve_msaa_to_front();
    } else {
        memcpy(g_fb_front, g_fb_back, sizeof(g_fb_front));
    }
    g_tri_count_last = g_tri_count_cur;
    g_back_dirty = 0;
    clear_backbuffer();
}

void gpu3d_commit_frame(void) {
    if (g_back_dirty) {
        gpu3d_swap_buffers();
    }
}

const uint8_t *gpu3d_get_fb_rgba(void) {
    return g_fb_front;
}

uint32_t gpu3d_get_last_tri_count(void) {
    return g_tri_count_last;
}
