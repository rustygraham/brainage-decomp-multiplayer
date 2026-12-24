/* HLE NitroSDK GX / GXS / G2 / G2S / G3 / G3X backed by virtualized DS MMIO,
 * VRAM (`g_nds_vram`), Palette (`g_nds_pal`), and OAM (`g_nds_oam`).
 */

#include "hle_internal.h"
#include "nds_mmio.h"
#include "gpu3d.h"
#include <math.h>
#include <stdint.h>
#include <string.h>

static uint32_t g_vram_bank_bg = 0;
static uint32_t g_vram_bank_obj = 0;
static uint32_t g_vram_bank_sub_bg = 0;
static uint32_t g_vram_bank_sub_obj = 0;
static uint32_t g_vram_bank_tex = 0;
static uint32_t g_vram_bank_tex_pltt = 0;
static uint32_t g_vram_bank_lcdc = 0;

void hle_gx_reset(void) {
    g_vram_bank_bg = 0;
    g_vram_bank_obj = 0;
    g_vram_bank_sub_bg = 0;
    g_vram_bank_sub_obj = 0;
    g_vram_bank_tex = 0;
    g_vram_bank_tex_pltt = 0;
    g_vram_bank_lcdc = 0;
}

static inline uint8_t *main_bg_char_ptr(int bg_idx) {
    uint32_t dispcnt = NDS_REG32(0x04000000U);
    uint16_t bgcnt = NDS_REG16(0x04000008U + (uint32_t)(bg_idx * 2));
    uint32_t base_step = ((dispcnt >> 24) & 7u) * 0x10000u;
    uint32_t char_base = ((uint32_t)((bgcnt >> 2) & 0xFu)) * 0x4000u;
    uint32_t off = (base_step + char_base) & (NDS_VRAM_MAIN_BG_SIZE - 1u);
    return &g_nds_vram[NDS_VRAM_MAIN_BG_OFF + off];
}

static inline uint8_t *main_bg_scr_ptr(int bg_idx) {
    uint32_t dispcnt = NDS_REG32(0x04000000U);
    uint16_t bgcnt = NDS_REG16(0x04000008U + (uint32_t)(bg_idx * 2));
    uint32_t base_step = ((dispcnt >> 27) & 7u) * 0x10000u;
    uint32_t scr_base = ((uint32_t)((bgcnt >> 8) & 0x1Fu)) * 0x800u;
    uint32_t off = (base_step + scr_base) & (NDS_VRAM_MAIN_BG_SIZE - 1u);
    return &g_nds_vram[NDS_VRAM_MAIN_BG_OFF + off];
}

static inline uint8_t *sub_bg_char_ptr(int bg_idx) {
    uint16_t bgcnt = NDS_REG16(0x04001008U + (uint32_t)(bg_idx * 2));
    uint32_t char_base = ((uint32_t)((bgcnt >> 2) & 0xFu)) * 0x4000u;
    uint32_t off = char_base & (NDS_VRAM_SUB_BG_SIZE - 1u);
    return &g_nds_vram[NDS_VRAM_SUB_BG_OFF + off];
}

static inline uint8_t *sub_bg_scr_ptr(int bg_idx) {
    uint16_t bgcnt = NDS_REG16(0x04001008U + (uint32_t)(bg_idx * 2));
    uint32_t scr_base = ((uint32_t)((bgcnt >> 8) & 0x1Fu)) * 0x800u;
    uint32_t off = scr_base & (NDS_VRAM_SUB_BG_SIZE - 1u);
    return &g_nds_vram[NDS_VRAM_SUB_BG_OFF + off];
}

static inline void safe_vram_copy(uint32_t region_off, uint32_t region_sz, const void *src, uint32_t dst_off, uint32_t sz) {
    if (!src || sz == 0u || dst_off >= region_sz) {
        return;
    }
    if (sz > region_sz - dst_off) {
        sz = region_sz - dst_off;
    }
    memcpy(&g_nds_vram[region_off + dst_off], src, sz);
}

static inline void safe_pal_copy(uint32_t pal_off, uint32_t pal_sz, const void *src, uint32_t dst_off, uint32_t sz) {
    if (!src || sz == 0u || dst_off >= pal_sz) {
        return;
    }
    if (sz > pal_sz - dst_off) {
        sz = pal_sz - dst_off;
    }
    memcpy(&g_nds_pal[pal_off + dst_off], src, sz);
}

/* ---- GX Init / Display Mode / Interrupts / Brightness ---- */

void GX_Init(void) {
    hle_gx_reset();
}

void GX_DispOn(void) {
    NDS_REG32(0x04000000U) |= 0x00010000U;
}

void GX_DispOff(void) {
    NDS_REG32(0x04000000U) &= ~0x00030000U;
}

void GX_SetGraphicsMode(uint32_t dispMode, uint32_t bgMode, uint32_t bg0_2d3d) {
    uint32_t cur = NDS_REG32(0x04000000U);
    cur &= ~(0x0003000Fu);
    cur |= ((dispMode & 3u) << 16) | (bgMode & 7u) | ((bg0_2d3d & 1u) << 3);
    NDS_REG32(0x04000000U) = cur;
}

void GX_VBlankIntr(int32_t enable) {
    if (enable) {
        NDS_REG16(0x04000004U) |= 0x0008u;
    } else {
        NDS_REG16(0x04000004U) &= (uint16_t)~0x0008u;
    }
}

int32_t GX_HBlankIntr(int32_t enable) {
    int32_t prev = (NDS_REG16(0x04000004U) & 0x0010u) ? 1 : 0;
    if (enable) {
        NDS_REG16(0x04000004U) |= 0x0010u;
    } else {
        NDS_REG16(0x04000004U) &= (uint16_t)~0x0010u;
    }
    return prev;
}

void GXx_SetMasterBrightness_(volatile uint16_t *reg, int32_t bright) {
    uint16_t val = 0;
    if (!reg) {
        return;
    }
    if (bright > 0) {
        if (bright > 16) bright = 16;
        val = (uint16_t)((1u << 14) | (uint32_t)bright);
    } else if (bright < 0) {
        int32_t mag = -bright;
        if (mag > 16) mag = 16;
        val = (uint16_t)((2u << 14) | (uint32_t)mag);
    }
    *reg = val;
}

/* ---- VRAM Bank Control ---- */

void GX_SetBankForBG(uint32_t vram) { g_vram_bank_bg = vram; }
void GX_SetBankForBGExtPltt(uint32_t vram) { (void)vram; }
void GX_SetBankForLCDC(uint32_t banks) { g_vram_bank_lcdc = banks; }
void GX_SetBankForOBJ(uint32_t vram) { g_vram_bank_obj = vram; }
void GX_SetBankForOBJExtPltt(uint32_t vram) { (void)vram; }
void GX_SetBankForSubBG(uint32_t vram) { g_vram_bank_sub_bg = vram; }
void GX_SetBankForSubBGExtPltt(uint32_t vram) { (void)vram; }
void GX_SetBankForSubOBJ(uint32_t vram) { g_vram_bank_sub_obj = vram; }
void GX_SetBankForSubOBJExtPltt(uint32_t vram) { (void)vram; }
void GX_SetBankForTex(uint32_t vram) { g_vram_bank_tex = vram; }
void GX_SetBankForTexPltt(uint32_t vram) { g_vram_bank_tex_pltt = vram; }

void GX_ResetBankForBG(void) { g_vram_bank_bg = 0; }
void GX_ResetBankForOBJ(void) { g_vram_bank_obj = 0; }
void GX_ResetBankForSubBG(void) { g_vram_bank_sub_bg = 0; }
void GX_ResetBankForSubOBJ(void) { g_vram_bank_sub_obj = 0; }
void GX_ResetBankForTex(void) { g_vram_bank_tex = 0; }
void GX_ResetBankForTexPltt(void) { g_vram_bank_tex_pltt = 0; }

void GX_DisableBankForBGExtPltt(void) {}
void GX_DisableBankForOBJExtPltt(void) {}
void GX_DisableBankForSubBGExtPltt(void) {}
void GX_DisableBankForSubOBJExtPltt(void) {}

/* ---- G2 / G2S BG Pointer Getters ---- */

void *G2_GetBG0CharPtr(void) { return (void *)main_bg_char_ptr(0); }
void *G2_GetBG0ScrPtr(void)  { return (void *)main_bg_scr_ptr(0); }
void *G2_GetBG1CharPtr(void) { return (void *)main_bg_char_ptr(1); }
void *G2_GetBG1ScrPtr(void)  { return (void *)main_bg_scr_ptr(1); }
void *G2_GetBG3CharPtr(void) { return (void *)main_bg_char_ptr(3); }
void *G2_GetBG3ScrPtr(void)  { return (void *)main_bg_scr_ptr(3); }

void *G2S_GetBG0CharPtr(void) { return (void *)sub_bg_char_ptr(0); }
void *G2S_GetBG0ScrPtr(void)  { return (void *)sub_bg_scr_ptr(0); }
void *G2S_GetBG1CharPtr(void) { return (void *)sub_bg_char_ptr(1); }
void *G2S_GetBG1ScrPtr(void)  { return (void *)sub_bg_scr_ptr(1); }
void *G2S_GetBG2CharPtr(void) { return (void *)sub_bg_char_ptr(2); }
void *G2S_GetBG2ScrPtr(void)  { return (void *)sub_bg_scr_ptr(2); }
void *G2S_GetBG3CharPtr(void) { return (void *)sub_bg_char_ptr(3); }
void *G2S_GetBG3ScrPtr(void)  { return (void *)sub_bg_scr_ptr(3); }

/* ---- G2x Blend & Affine Helpers ---- */

void G2x_SetBlendAlpha_(volatile uint32_t *reg, int plane1, int plane2, int ev1, int ev2) {
    if (!reg) {
        return;
    }
    volatile uint16_t *r16 = (volatile uint16_t *)reg;
    r16[0] = (uint16_t)((plane1 & 0x3Fu) | (1u << 6) | ((plane2 & 0x3Fu) << 8));
    r16[1] = (uint16_t)((ev1 & 0x1Fu) | ((ev2 & 0x1Fu) << 8));
}

void G2x_SetBlendBrightness_(volatile uint16_t *reg, int plane, int brightness) {
    if (!reg) {
        return;
    }
    if (brightness >= 0) {
        if (brightness > 16) brightness = 16;
        reg[0] = (uint16_t)((plane & 0x3Fu) | (2u << 6));
        reg[2] = (uint16_t)brightness;
    } else {
        int mag = -brightness;
        if (mag > 16) mag = 16;
        reg[0] = (uint16_t)((plane & 0x3Fu) | (3u << 6));
        reg[2] = (uint16_t)mag;
    }
}

void G2x_SetBGyAffine_(void *reg, const void *m_ptr, int32_t cx, int32_t cy, int32_t dx, int32_t dy) {
    const int32_t *m = (const int32_t *)m_ptr;
    volatile uint16_t *r16 = (volatile uint16_t *)reg;
    volatile uint32_t *r32 = (volatile uint32_t *)reg;
    int32_t pa, pb, pc, pd, rx, ry;
    if (!reg || !m) {
        return;
    }
    /* MtxFx22 (20.12) -> DS affine PA..PD (8.8) */
    pa = m[0] >> 4;
    pb = m[1] >> 4;
    pc = m[2] >> 4;
    pd = m[3] >> 4;
    r16[0] = (uint16_t)pa;
    r16[1] = (uint16_t)pb;
    r16[2] = (uint16_t)pc;
    r16[3] = (uint16_t)pd;
    rx = (cx << 8) - pa * (cx + dx) - pb * (cy + dy);
    ry = (cy << 8) - pc * (cx + dx) - pd * (cy + dy);
    r32[2] = (uint32_t)rx;
    r32[3] = (uint32_t)ry;
}

/* ---- Main Engine VRAM / Palette Loaders ---- */

static inline void load_main_bg_char(int bg, const void *src, uint32_t off, uint32_t sz) {
    uint8_t *base = main_bg_char_ptr(bg);
    uint32_t base_off = (uint32_t)(base - &g_nds_vram[NDS_VRAM_MAIN_BG_OFF]);
    safe_vram_copy(NDS_VRAM_MAIN_BG_OFF, NDS_VRAM_MAIN_BG_SIZE, src, base_off + off, sz);
}

static inline void load_main_bg_scr(int bg, const void *src, uint32_t off, uint32_t sz) {
    uint8_t *base = main_bg_scr_ptr(bg);
    uint32_t base_off = (uint32_t)(base - &g_nds_vram[NDS_VRAM_MAIN_BG_OFF]);
    safe_vram_copy(NDS_VRAM_MAIN_BG_OFF, NDS_VRAM_MAIN_BG_SIZE, src, base_off + off, sz);
}

static inline void load_sub_bg_char(int bg, const void *src, uint32_t off, uint32_t sz) {
    uint8_t *base = sub_bg_char_ptr(bg);
    uint32_t base_off = (uint32_t)(base - &g_nds_vram[NDS_VRAM_SUB_BG_OFF]);
    safe_vram_copy(NDS_VRAM_SUB_BG_OFF, NDS_VRAM_SUB_BG_SIZE, src, base_off + off, sz);
}

static inline void load_sub_bg_scr(int bg, const void *src, uint32_t off, uint32_t sz) {
    uint8_t *base = sub_bg_scr_ptr(bg);
    uint32_t base_off = (uint32_t)(base - &g_nds_vram[NDS_VRAM_SUB_BG_OFF]);
    safe_vram_copy(NDS_VRAM_SUB_BG_OFF, NDS_VRAM_SUB_BG_SIZE, src, base_off + off, sz);
}

void GX_LoadBG0Char(const void *src, uint32_t off, uint32_t sz) { load_main_bg_char(0, src, off, sz); }
void GX_LoadBG1Char(const void *src, uint32_t off, uint32_t sz) { load_main_bg_char(1, src, off, sz); }
void GX_LoadBG2Char(const void *src, uint32_t off, uint32_t sz) { load_main_bg_char(2, src, off, sz); }
void GX_LoadBG3Char(const void *src, uint32_t off, uint32_t sz) { load_main_bg_char(3, src, off, sz); }

void GX_LoadBG0Scr(const void *src, uint32_t off, uint32_t sz)  { load_main_bg_scr(0, src, off, sz); }
void GX_LoadBG1Scr(const void *src, uint32_t off, uint32_t sz)  { load_main_bg_scr(1, src, off, sz); }
void GX_LoadBG2Scr(const void *src, uint32_t off, uint32_t sz)  { load_main_bg_scr(2, src, off, sz); }
void GX_LoadBG3Scr(const void *src, uint32_t off, uint32_t sz)  { load_main_bg_scr(3, src, off, sz); }

void GX_LoadBGPltt(const void *src, uint32_t off, uint32_t sz)  { safe_pal_copy(0x000u, 0x200u, src, off, sz); }
void GX_LoadOBJPltt(const void *src, uint32_t off, uint32_t sz) { safe_pal_copy(0x200u, 0x200u, src, off, sz); }
void GX_LoadOBJ(const void *src, uint32_t off, uint32_t sz)     { safe_vram_copy(NDS_VRAM_MAIN_OBJ_OFF, NDS_VRAM_MAIN_OBJ_SIZE, src, off, sz); }

/* ---- Sub Engine VRAM / Palette Loaders ---- */

void GXS_LoadBG0Char(const void *src, uint32_t off, uint32_t sz) { load_sub_bg_char(0, src, off, sz); }
void GXS_LoadBG1Char(const void *src, uint32_t off, uint32_t sz) { load_sub_bg_char(1, src, off, sz); }
void GXS_LoadBG2Char(const void *src, uint32_t off, uint32_t sz) { load_sub_bg_char(2, src, off, sz); }
void GXS_LoadBG3Char(const void *src, uint32_t off, uint32_t sz) { load_sub_bg_char(3, src, off, sz); }

void GXS_LoadBG0Scr(const void *src, uint32_t off, uint32_t sz)  { load_sub_bg_scr(0, src, off, sz); }
void GXS_LoadBG1Scr(const void *src, uint32_t off, uint32_t sz)  { load_sub_bg_scr(1, src, off, sz); }
void GXS_LoadBG2Scr(const void *src, uint32_t off, uint32_t sz)  { load_sub_bg_scr(2, src, off, sz); }
void GXS_LoadBG3Scr(const void *src, uint32_t off, uint32_t sz)  { load_sub_bg_scr(3, src, off, sz); }

void GXS_LoadBGPltt(const void *src, uint32_t off, uint32_t sz)  { safe_pal_copy(0x400u, 0x200u, src, off, sz); }
void GXS_LoadOBJPltt(const void *src, uint32_t off, uint32_t sz) { safe_pal_copy(0x600u, 0x200u, src, off, sz); }
void GXS_LoadOBJ(const void *src, uint32_t off, uint32_t sz)     { safe_vram_copy(NDS_VRAM_SUB_OBJ_OFF, NDS_VRAM_SUB_OBJ_SIZE, src, off, sz); }

/* ---- 3D Texture & Texture-Palette VRAM Loaders ---- */

void GX_BeginLoadTex(void) {}
void GX_EndLoadTex(void) {}

void GX_LoadTex(const void *src, uint32_t dst_off, uint32_t sz) {
    if (!src || sz == 0u || dst_off >= NDS_TEX_VRAM_SIZE) {
        return;
    }
    if (sz > NDS_TEX_VRAM_SIZE - dst_off) {
        sz = NDS_TEX_VRAM_SIZE - dst_off;
    }
    memcpy(&g_nds_tex_vram[dst_off], src, sz);
}

void GX_BeginLoadTexPltt(void) {}
void GX_EndLoadTexPltt(void) {}

void GX_LoadTexPltt(const void *src, uint32_t dst_off, uint32_t sz) {
    if (!src || sz == 0u || dst_off >= NDS_TEX_PLTT_SIZE) {
        return;
    }
    if (sz > NDS_TEX_PLTT_SIZE - dst_off) {
        sz = NDS_TEX_PLTT_SIZE - dst_off;
    }
    memcpy(&g_nds_tex_pltt[dst_off], src, sz);
}

/* ---- 3D Geometry Engine (backed by software gpu3d.c) ---- */

static inline void set_disp3dcnt_bit(uint16_t mask, int enable) {
    uint16_t v = NDS_REG16(0x04000060U) & (uint16_t)~0x3000u; /* preserve non-status bits */
    if (enable) {
        v |= mask;
    } else {
        v &= (uint16_t)~mask;
    }
    NDS_REG16(0x04000060U) = v;
}

void G3X_AntiAlias(int enable) {
    set_disp3dcnt_bit(0x0010u, enable);
}

void G3X_AlphaBlend(int enable) {
    set_disp3dcnt_bit(0x0008u, enable);
}

void G3X_AlphaTest(int enable, int ref) {
    set_disp3dcnt_bit(0x0004u, enable);
    NDS_REG8(0x04000340U) = (uint8_t)(ref & 0x1F);
}

void G3X_EdgeMarking(int enable) {
    set_disp3dcnt_bit(0x0020u, enable);
}

void G3X_InitMtxStack(void) {
    gpu3d_reset_mtx_stack();
}

void G3X_Reset(void) {
    gpu3d_reset();
}

void G3X_ResetMtxStack(void) {
    gpu3d_reset_mtx_stack();
}

void G3X_SetHOffset(int32_t offset) {
    gpu3d_set_hoffset(offset);
}

void G3X_SetClearColor(uint16_t rgb, uint32_t alpha, uint32_t depth, uint32_t polygonID, int32_t fog) {
    gpu3d_set_clear_color(rgb, (uint8_t)alpha, (uint16_t)depth, (uint8_t)polygonID, (int)fog);
}

void G3_Shininess(const void *table) {
    gpu3d_set_shininess((const uint32_t *)table);
}

void G3_SwapBuffers(uint32_t am, uint32_t zw) {
    (void)am; (void)zw;
    gpu3d_swap_buffers();
}

static inline int32_t double_to_fx32(double v) {
    double scaled = v * 4096.0;
    if (scaled > 2147483647.0) return 2147483647;
    if (scaled < -2147483648.0) return (int32_t)0x80000000u;
    return (int32_t)scaled;
}

void G3i_FrustumW_(int32_t t, int32_t b, int32_t l, int32_t r, int32_t n, int32_t f, int32_t scaleW, int32_t draw, void *mtx) {
    int32_t m[16];
    double dt = (double)t / 4096.0;
    double db = (double)b / 4096.0;
    double dl = (double)l / 4096.0;
    double dr = (double)r / 4096.0;
    double dn = (double)n / 4096.0;
    double df = (double)f / 4096.0;
    double sw = (double)scaleW / 4096.0;
    double rl = dr - dl;
    double tb = dt - db;
    double fn = df - dn;

    memset(m, 0, sizeof(m));
    if (fabs(rl) > 1e-9 && fabs(tb) > 1e-9 && fabs(fn) > 1e-9) {
        m[0]  = double_to_fx32((2.0 * dn / rl) * sw);
        m[5]  = double_to_fx32((2.0 * dn / tb) * sw);
        m[8]  = double_to_fx32(((dr + dl) / rl) * sw);
        m[9]  = double_to_fx32(((dt + db) / tb) * sw);
        m[10] = double_to_fx32((-(df + dn) / fn) * sw);
        m[11] = double_to_fx32(-sw);
        m[14] = double_to_fx32((-(2.0 * df * dn) / fn) * sw);
    }
    if (mtx) {
        memcpy(mtx, m, sizeof(m));
    }
    if (draw) {
        uint32_t mode = 0u;
        gpu3d_exec_cmd(0x10, &mode, 1);
        gpu3d_exec_cmd(0x16, (const uint32_t *)m, 16);
    }
}

void G3i_LookAt_(const void *camPos, const void *camUp, const void *target, int32_t draw, void *mtx) {
    const int32_t *pos = (const int32_t *)camPos;
    const int32_t *up  = (const int32_t *)camUp;
    const int32_t *tgt = (const int32_t *)target;
    int32_t m[12];
    memset(m, 0, sizeof(m));

    if (pos && up && tgt) {
        double px = (double)pos[0] / 4096.0, py = (double)pos[1] / 4096.0, pz = (double)pos[2] / 4096.0;
        double ux = (double)up[0]  / 4096.0, uy = (double)up[1]  / 4096.0, uz = (double)up[2]  / 4096.0;
        double tx = (double)tgt[0] / 4096.0, ty = (double)tgt[1] / 4096.0, tz = (double)tgt[2] / 4096.0;

        /* look = normalize(camPos - target) */
        double lx = px - tx, ly = py - ty, lz = pz - tz;
        double llen = sqrt(lx * lx + ly * ly + lz * lz);
        if (llen > 1e-9) { lx /= llen; ly /= llen; lz /= llen; }

        /* right = normalize(camUp x look) */
        double rx = uy * lz - uz * ly;
        double ry = uz * lx - ux * lz;
        double rz = ux * ly - uy * lx;
        double rlen = sqrt(rx * rx + ry * ry + rz * rz);
        if (rlen > 1e-9) { rx /= rlen; ry /= rlen; rz /= rlen; }

        /* true_up = look x right */
        double tux = ly * rz - lz * ry;
        double tuy = lz * rx - lx * rz;
        double tuz = lx * ry - ly * rx;

        /* Row-vector 4x3 view matrix */
        m[0]  = double_to_fx32(rx);  m[1]  = double_to_fx32(tux); m[2]  = double_to_fx32(lx);
        m[3]  = double_to_fx32(ry);  m[4]  = double_to_fx32(tuy); m[5]  = double_to_fx32(ly);
        m[6]  = double_to_fx32(rz);  m[7]  = double_to_fx32(tuz); m[8]  = double_to_fx32(lz);
        m[9]  = double_to_fx32(-(px * rx  + py * ry  + pz * rz));
        m[10] = double_to_fx32(-(px * tux + py * tuy + pz * tuz));
        m[11] = double_to_fx32(-(px * lx  + py * ly  + pz * lz));
    }
    if (mtx) {
        memcpy(mtx, m, sizeof(m));
    }
    if (draw) {
        uint32_t mode = 2u;
        gpu3d_exec_cmd(0x10, &mode, 1);
        gpu3d_exec_cmd(0x17, (const uint32_t *)m, 12);
    }
}
