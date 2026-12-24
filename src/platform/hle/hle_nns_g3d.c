/* HLE NitroSystem NNS_G3d & NNS_Gfd — Real MDL0/SBC/BCA0 3D engine & VRAM allocators.
 *
 * Drives the software DS 3D geometry engine (`src/platform/gpu3d.c`) directly from
 * retail NSBMD (`BMD0`/`MDL0`/`TEX0`) and NSBCA (`BCA0`) resources loaded from NitroFS.
 */

#include "gpu3d.h"
#include "nds_mmio.h"
#include <math.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>

extern void GX_BeginLoadTex(void);
extern void GX_LoadTex(const void *src, uint32_t dst_off, uint32_t sz);
extern void GX_EndLoadTex(void);
extern void GX_BeginLoadTexPltt(void);
extern void GX_LoadTexPltt(const void *src, uint32_t dst_off, uint32_t sz);
extern void GX_EndLoadTexPltt(void);
extern void G3i_FrustumW_(int32_t t, int32_t b, int32_t l, int32_t r, int32_t n, int32_t f, int32_t scaleW, int32_t draw, void *mtx);
extern void G3i_LookAt_(const void *camPos, const void *camUp, const void *target, int32_t draw, void *mtx);

/* Backed by arm9_bss.c (`unsigned int NNS_G3dGlb[160]`, 640 bytes) */
extern uint32_t NNS_G3dGlb[];

/* Canonical NNSG3dGlb layout matching kawashima3d_render.c & upstream nns_g3d_glb_020909bc.c */
typedef struct {
    int32_t x, y, z;
} G3dVecFx32;

typedef struct {
    uint32_t   cmd;            /* +0x000 */
    uint32_t   pad_04;         /* +0x004 */
    int32_t    projMtx[16];    /* +0x008 (MtxFx44) */
    uint32_t   field_48;       /* +0x048 */
    int32_t    cameraMtx[12];  /* +0x04C (MtxFx43) */
    uint32_t   cmd_7c;         /* +0x07C */
    uint32_t   lvec[4];        /* +0x080 */
    uint32_t   cmd_90;         /* +0x090 */
    uint32_t   prmMatColor0;   /* +0x094 */
    uint32_t   prmMatColor1;   /* +0x098 */
    uint32_t   prmPolygonAttr; /* +0x09C */
    uint32_t   prmViewPort;    /* +0x0A0 */
    uint32_t   cmd_a4;         /* +0x0A4 */
    uint32_t   lcol[4];        /* +0x0A8 */
    uint32_t   cmd_b8;         /* +0x0B8 */
    int32_t    baseRot[9];     /* +0x0BC (MtxFx33) */
    G3dVecFx32 baseTrans;      /* +0x0E0 */
    G3dVecFx32 baseScale;      /* +0x0EC */
    uint32_t   prmTexImage;    /* +0x0F8 */
    uint32_t   flag;           /* +0x0FC */
    uint8_t    pad_100[0x140]; /* +0x100 */
    G3dVecFx32 camPos;         /* +0x240 */
    G3dVecFx32 camUp;          /* +0x24C */
    G3dVecFx32 camTarget;      /* +0x258 */
} NnsG3dGlbFull;

static inline NnsG3dGlbFull *glb_ptr(void) {
    return (NnsG3dGlbFull *)(void *)NNS_G3dGlb;
}

static inline uint16_t rd16(const uint8_t *p) {
    return (uint16_t)p[0] | ((uint16_t)p[1] << 8);
}

static inline int16_t rds16(const uint8_t *p) {
    return (int16_t)rd16(p);
}

static inline uint32_t rd32(const uint8_t *p) {
    return (uint32_t)p[0]
         | ((uint32_t)p[1] << 8)
         | ((uint32_t)p[2] << 16)
         | ((uint32_t)p[3] << 24);
}

static inline int32_t rds32(const uint8_t *p) {
    return (int32_t)rd32(p);
}

static inline void wr32(uint8_t *p, uint32_t v) {
    p[0] = (uint8_t)(v & 0xFFu);
    p[1] = (uint8_t)((v >> 8) & 0xFFu);
    p[2] = (uint8_t)((v >> 16) & 0xFFu);
    p[3] = (uint8_t)((v >> 24) & 0xFFu);
}

/* Fallback dummy MDL0 set & animation object */
static uint8_t g_dummy_mdl_set[64];
static uint8_t g_dummy_anm_res[64];

typedef struct {
    void *(*pfAlloc)(void *alloc, uint32_t size);
    void  (*pfFree)(void *alloc, void *mem);
} AllocFunc;

typedef struct {
    const AllocFunc *pFunc;
    void            *pHeap;
} AllocObj;

/* Canonical NNSG3dAnmObj layout (matches Kawashima3DAnmObj at +0x00..+0x0B) */
typedef struct G3dAnmObj {
    int32_t           frame;       /* +0x00 (fx32) */
    int32_t           ratio;       /* +0x04 (fx32, 0..0x1000) */
    void             *resAnm;      /* +0x08 (points to NNSG3dResJntAnm) */
    void             *func;        /* +0x0C */
    struct G3dAnmObj *next;        /* +0x10 */
    void             *resTex;      /* +0x14 */
    uint8_t           priority;    /* +0x18 */
    uint8_t           numMapData;  /* +0x19 */
    uint16_t          mapData[64]; /* +0x1A */
} G3dAnmObj;

/* Canonical NNSG3dRenderObj layout (fits inside Kawashima3D::renderObj[0x54]) */
typedef struct G3dRenderObj {
    uint32_t   flag;      /* +0x00 */
    uint8_t   *resMdl;    /* +0x04 */
    G3dAnmObj *anmMat;    /* +0x08 */
    void      *funcMat;   /* +0x0C */
    G3dAnmObj *anmJnt;    /* +0x10 */
    void      *funcJnt;   /* +0x14 */
    G3dAnmObj *anmVis;    /* +0x18 */
    void      *funcVis;   /* +0x1C */
} G3dRenderObj;

/* ---- NitroSystem Dictionary Helpers ---- */

static uint32_t dict_count(const uint8_t *dict) {
    return dict ? (uint32_t)dict[1] : 0u;
}

static const uint8_t *dict_entry_data(const uint8_t *dict, uint32_t idx) {
    uint16_t ofs_entry = rd16(dict + 6u);
    const uint8_t *hdr = dict + ofs_entry;
    uint16_t unit_sz = rd16(hdr + 0u);
    return hdr + 4u + idx * (uint32_t)unit_sz;
}

static const uint8_t *dict_entry_name(const uint8_t *dict, uint32_t idx) {
    uint16_t ofs_entry = rd16(dict + 6u);
    const uint8_t *hdr = dict + ofs_entry;
    uint16_t ofs_name = rd16(hdr + 2u);
    return hdr + ofs_name + idx * 16u;
}

static const uint8_t *dict_find_by_name(const uint8_t *dict, const uint8_t *name16) {
    uint32_t n = dict_count(dict);
    uint32_t i;
    for (i = 0; i < n; i++) {
        if (memcmp(dict_entry_name(dict, i), name16, 16) == 0) {
            return dict_entry_data(dict, i);
        }
    }
    return 0;
}

/* ---- NNS_Gfd Frame Texture & Palette VRAM Allocators ---- */

static uint32_t g_tex_vram_cursor = 0;
static uint32_t g_pltt_vram_cursor = 0;
static uint32_t g_tex_vram_limit = NDS_TEX_VRAM_SIZE;
static uint32_t g_pltt_vram_limit = NDS_TEX_PLTT_SIZE;

void NNS_GfdInitFrmTexVramManager(int numSlots, int useAsDefault) {
    (void)useAsDefault;
    g_tex_vram_cursor = 0;
    g_tex_vram_limit = (numSlots > 0) ? ((uint32_t)numSlots * 0x20000u) : NDS_TEX_VRAM_SIZE;
    if (g_tex_vram_limit > NDS_TEX_VRAM_SIZE) {
        g_tex_vram_limit = NDS_TEX_VRAM_SIZE;
    }
}

void NNS_GfdInitFrmPlttVramManager(int szByte, int useAsDefault) {
    (void)useAsDefault;
    g_pltt_vram_cursor = 0;
    g_pltt_vram_limit = (szByte > 0) ? (uint32_t)szByte : NDS_TEX_PLTT_SIZE;
    if (g_pltt_vram_limit > NDS_TEX_PLTT_SIZE) {
        g_pltt_vram_limit = NDS_TEX_PLTT_SIZE;
    }
}

/* Standard NitroSystem TexKey / PlttKey encoding: bits 0..15 = addr >> 3, bits 16..30 = size >> 4 */
uint32_t NNS_GfdAllocTexVram(uint32_t szByte, int is4x4comp, uint32_t opt) {
    uint32_t aligned_sz = (szByte + 15u) & ~15u;
    uint32_t addr;
    (void)opt;
    if (aligned_sz == 0u) return 0u;
    if (g_tex_vram_cursor + aligned_sz > g_tex_vram_limit) return 0u;
    addr = g_tex_vram_cursor;
    g_tex_vram_cursor += aligned_sz;
    return ((addr >> 3) & 0xFFFFu) | (((aligned_sz >> 4) & 0x7FFFu) << 16) | (is4x4comp ? 0x80000000u : 0u);
}

int NNS_GfdFreeTexVram(uint32_t key) { (void)key; return 0; }

uint32_t NNS_GfdGetTexKeyAddr(uint32_t key) {
    return (key & 0xFFFFu) << 3;
}

uint32_t NNS_GfdAllocPlttVram(uint32_t szByte, int is4pltt, uint32_t opt) {
    uint32_t aligned_sz = (szByte + 15u) & ~15u;
    uint32_t addr;
    (void)opt;
    if (aligned_sz == 0u) return 0u;
    if (g_pltt_vram_cursor + aligned_sz > g_pltt_vram_limit) return 0u;
    addr = g_pltt_vram_cursor;
    g_pltt_vram_cursor += aligned_sz;
    return ((addr >> 3) & 0xFFFFu) | (((aligned_sz >> 4) & 0x7FFFu) << 16) | (is4pltt ? 0x80000000u : 0u);
}

int NNS_GfdFreePlttVram(uint32_t key) { (void)key; return 0; }

uint32_t NNS_GfdGetPlttKeyAddr(uint32_t key) {
    return (key & 0xFFFFu) << 3;
}

int NNSi_GfdDefaultFuncAllocTexVram(void)  { return 0; }
int NNSi_GfdDefaultFuncFreeTexVram(void)   { return 0; }
int NNSi_GfdDefaultFuncAllocPlttVram(void) { return 0; }
int NNSi_GfdDefaultFuncFreePlttVram(void)  { return 0; }

/* ---- Global Camera / Transform / Lighting State (`NNS_G3dGlb`) ---- */

void NNS_G3dGlbInit(void) {
    NnsG3dGlbFull *g = glb_ptr();
    memset(g, 0, sizeof(*g));
    g->cmd = 0x17101610u;
    g->field_48 = 2u;
    g->cmd_7c = 0x32323232u;
    g->cmd_90 = 0x60293130u;
    g->cmd_a4 = 0x33333333u;
    g->cmd_b8 = 0x002a1b19u;

    /* Identity projMtx, cameraMtx, baseRot */
    g->projMtx[0] = g->projMtx[5] = g->projMtx[10] = g->projMtx[15] = 0x1000;
    g->cameraMtx[0] = g->cameraMtx[4] = g->cameraMtx[8] = 0x1000;
    g->baseRot[0] = g->baseRot[4] = g->baseRot[8] = 0x1000;
    g->baseScale.x = g->baseScale.y = g->baseScale.z = 0x1000;

    /* Default NitroSystem lights & viewport */
    g->lvec[0] = 0x2d8b62d8u;
    g->lvec[1] = 0x40000200u;
    g->lvec[2] = 0x800001ffu;
    g->lvec[3] = 0xc0080000u;
    g->prmMatColor0 = 0x4210c210u;
    g->prmMatColor1 = 0x4210c210u;
    g->prmPolygonAttr = 0x001f008fu;
    g->prmViewPort = 0xbfff0000u;
    g->lcol[0] = 0x00007fffu;
    g->lcol[1] = 0x4000001fu;
    g->lcol[2] = 0x800003e0u;
    g->lcol[3] = 0xc0007c00u;

    g->camUp.y = 0x1000;
    g->camTarget.z = -0x1000;
}

void NNS_G3dInit(void) {
    gpu3d_init();
    NNS_G3dGlbInit();
}

void NNS_G3dGeFlushBuffer(void) {}

void NNS_G3dGlbLightColor(uint32_t id, uint16_t color) {
    if (id < 4u) {
        glb_ptr()->lcol[id] = (id << 30) | (uint32_t)color;
    }
}

void NNS_G3dGlbLightVector(uint32_t id, int16_t x, int16_t y, int16_t z) {
    if (id < 4u) {
        uint32_t ux = ((uint32_t)((int32_t)x >> 3)) & 0x3FFu;
        uint32_t uy = ((uint32_t)((int32_t)y >> 3)) & 0x3FFu;
        uint32_t uz = ((uint32_t)((int32_t)z >> 3)) & 0x3FFu;
        glb_ptr()->lvec[id] = ux | (uy << 10) | (uz << 20) | (id << 30);
    }
}

void NNS_G3dGlbSetBaseScale(const void *v_ptr) {
    const G3dVecFx32 *v = (const G3dVecFx32 *)v_ptr;
    if (v) {
        glb_ptr()->baseScale = *v;
        glb_ptr()->flag &= ~0xA4u;
    }
}

void NNS_G3dGlbSetBaseTrans(const void *v_ptr) {
    const G3dVecFx32 *v = (const G3dVecFx32 *)v_ptr;
    if (v) {
        glb_ptr()->baseTrans = *v;
        glb_ptr()->flag &= ~0xA4u;
    }
}

void NNS_G3dGlbSetBaseRot(const void *m_ptr) {
    if (m_ptr) {
        memcpy(glb_ptr()->baseRot, m_ptr, 36);
        glb_ptr()->flag &= ~0xA4u;
    }
}

void NNS_G3dGlbPerspective(int32_t fovySin, int32_t fovyCos, int32_t aspect, int32_t n, int32_t f) {
    int32_t top = (fovyCos != 0) ? (int32_t)(((int64_t)n * fovySin) / fovyCos) : n;
    int32_t right = (int32_t)(((int64_t)top * aspect) >> 12);
    G3i_FrustumW_(top, -top, -right, right, n, f, 0x1000, 0, glb_ptr()->projMtx);
    glb_ptr()->flag &= ~0x50u;
}

void NNS_G3dGlbLookAt(const void *camPos, const void *camUp, const void *target) {
    NnsG3dGlbFull *g = glb_ptr();
    if (camPos) g->camPos = *(const G3dVecFx32 *)camPos;
    if (camUp)  g->camUp  = *(const G3dVecFx32 *)camUp;
    if (target) g->camTarget = *(const G3dVecFx32 *)target;
    G3i_LookAt_(camPos, camUp, target, 0, g->cameraMtx);
    g->flag &= ~0xE8u;
}

void NNS_G3dGlbFlushP(void) {
    NnsG3dGlbFull *g = glb_ptr();
    uint32_t mode0 = 0u, mode2 = 2u;
    int32_t base_rt[12];
    int i;

    /* 1. Load Projection matrix */
    gpu3d_exec_cmd(0x10, &mode0, 1);
    gpu3d_exec_cmd(0x16, (const uint32_t *)g->projMtx, 16);

    /* 2. Load Camera/View matrix into Pos+Vec */
    gpu3d_exec_cmd(0x10, &mode2, 1);
    gpu3d_exec_cmd(0x17, (const uint32_t *)g->cameraMtx, 12);

    /* 3. Lights in camera space, default material/poly/viewport */
    for (i = 0; i < 4; i++) {
        gpu3d_exec_cmd(0x32, &g->lvec[i], 1);
    }
    gpu3d_exec_cmd(0x30, &g->prmMatColor0, 1);
    gpu3d_exec_cmd(0x31, &g->prmMatColor1, 1);
    gpu3d_exec_cmd(0x29, &g->prmPolygonAttr, 1);
    gpu3d_exec_cmd(0x60, &g->prmViewPort, 1);
    for (i = 0; i < 4; i++) {
        gpu3d_exec_cmd(0x33, &g->lcol[i], 1);
    }

    /* 4. Apply baseRot + baseTrans, then baseScale */
    memcpy(&base_rt[0], g->baseRot, 36);
    base_rt[9]  = g->baseTrans.x;
    base_rt[10] = g->baseTrans.y;
    base_rt[11] = g->baseTrans.z;
    gpu3d_exec_cmd(0x19, (const uint32_t *)base_rt, 12);
    gpu3d_exec_cmd(0x1B, (const uint32_t *)&g->baseScale, 3);
    gpu3d_exec_cmd(0x2A, &g->prmTexImage, 1);

    g->flag &= ~3u;
}

void NNS_G3dGlbFlushVP(void)  { NNS_G3dGlbFlushP(); }
void NNS_G3dGlbFlushWVP(void) { NNS_G3dGlbFlushP(); }

/* ---- BMD0 / TEX0 Resource Setup & Texture/Palette Binding ---- */

uint8_t *NNS_G3dGetMdlSet(void *res_ptr) {
    uint8_t *p = (uint8_t *)res_ptr;
    if (p && memcmp(p, "BMD0", 4) == 0) {
        uint16_t num_blocks = rd16(p + 14u);
        uint16_t i;
        for (i = 0; i < num_blocks; i++) {
            uint32_t off = rd32(p + 16u + (uint32_t)i * 4u);
            if (memcmp(p + off, "MDL0", 4) == 0) {
                return p + off;
            }
        }
    }
    return g_dummy_mdl_set;
}

static uint8_t *find_tex_block(void *res_ptr) {
    uint8_t *p = (uint8_t *)res_ptr;
    if (p && (memcmp(p, "BMD0", 4) == 0 || memcmp(p, "BTX0", 4) == 0)) {
        uint16_t num_blocks = rd16(p + 14u);
        uint16_t i;
        for (i = 0; i < num_blocks; i++) {
            uint32_t off = rd32(p + 16u + (uint32_t)i * 4u);
            if (memcmp(p + off, "TEX0", 4) == 0) {
                return p + off;
            }
        }
    }
    return 0;
}

void NNS_G3dTexLoad(void *tex_blk_ptr, int exec_begin_end) {
    uint8_t *tb = (uint8_t *)tex_blk_ptr;
    uint32_t key, sz, ofs;
    if (!tb) return;
    key = rd32(tb + 0x08u);
    sz  = (uint32_t)rd16(tb + 0x0Cu) << 3;
    ofs = rd32(tb + 0x14u);
    if (sz > 0u) {
        if (exec_begin_end) GX_BeginLoadTex();
        GX_LoadTex(tb + ofs, NNS_GfdGetTexKeyAddr(key), sz);
        if (exec_begin_end) GX_EndLoadTex();
    }
}

void NNS_G3dPlttLoad(void *tex_blk_ptr, int exec_begin_end) {
    uint8_t *tb = (uint8_t *)tex_blk_ptr;
    uint32_t key, sz, ofs;
    if (!tb) return;
    key = rd32(tb + 0x2Cu);
    sz  = (uint32_t)rd16(tb + 0x30u) << 3;
    ofs = rd32(tb + 0x38u);
    if (sz > 0u) {
        if (exec_begin_end) GX_BeginLoadTexPltt();
        GX_LoadTexPltt(tb + ofs, NNS_GfdGetPlttKeyAddr(key), sz);
        if (exec_begin_end) GX_EndLoadTexPltt();
    }
}

int NNS_G3dBindMdlTex(void *mdl_ptr, void *tex_blk_ptr) {
    uint8_t *mdl = (uint8_t *)mdl_ptr;
    uint8_t *tb  = (uint8_t *)tex_blk_ptr;
    uint32_t ofs_mat;
    uint8_t *mat_base;
    uint16_t ofs_t2m;
    const uint8_t *tex_dict;
    uint32_t tex_vram_base;
    uint32_t i, n;
    if (!mdl || !tb) return 0;
    ofs_mat = rd32(mdl + 8u);
    mat_base = mdl + ofs_mat;
    ofs_t2m = rd16(mat_base + 0u);
    if (!ofs_t2m) return 1;
    tex_dict = tb + rd16(tb + 0x0Eu);
    tex_vram_base = NNS_GfdGetTexKeyAddr(rd32(tb + 0x08u)) >> 3;
    n = dict_count(mat_base + ofs_t2m);
    for (i = 0; i < n; i++) {
        const uint8_t *name16 = dict_entry_name(mat_base + ofs_t2m, i);
        const uint8_t *tentry = dict_find_by_name(tex_dict, name16);
        const uint8_t *bind_data = dict_entry_data(mat_base + ofs_t2m, i);
        if (tentry) {
            uint32_t tp = rd32(tentry);
            uint32_t bound_tp = (tp & ~0xFFFFu) | (((tp & 0xFFFFu) + tex_vram_base) & 0xFFFFu);
            uint16_t list_ofs = rd16(bind_data);
            uint8_t  num_mats = bind_data[2];
            uint8_t  k;
            for (k = 0; k < num_mats; k++) {
                uint8_t mid = mat_base[list_ofs + k];
                uint32_t m_off = rd32(dict_entry_data(mat_base + 4u, mid));
                uint8_t *md = mat_base + m_off;
                uint32_t cur_tp = rd32(md + 0x14u);
                wr32(md + 0x14u, (cur_tp & 0xC00F0000u) | (bound_tp & ~0xC00F0000u));
            }
        }
    }
    return 1;
}

int NNS_G3dBindMdlPltt(void *mdl_ptr, void *tex_blk_ptr) {
    uint8_t *mdl = (uint8_t *)mdl_ptr;
    uint8_t *tb  = (uint8_t *)tex_blk_ptr;
    uint32_t ofs_mat;
    uint8_t *mat_base;
    uint16_t ofs_p2m;
    const uint8_t *pltt_dict;
    uint32_t pltt_vram_base;
    uint32_t i, n;
    if (!mdl || !tb) return 0;
    ofs_mat = rd32(mdl + 8u);
    mat_base = mdl + ofs_mat;
    ofs_p2m = rd16(mat_base + 2u);
    if (!ofs_p2m) return 1;
    pltt_dict = tb + rd16(tb + 0x34u);
    pltt_vram_base = NNS_GfdGetPlttKeyAddr(rd32(tb + 0x2Cu));
    n = dict_count(mat_base + ofs_p2m);
    for (i = 0; i < n; i++) {
        const uint8_t *name16 = dict_entry_name(mat_base + ofs_p2m, i);
        const uint8_t *pentry = dict_find_by_name(pltt_dict, name16);
        const uint8_t *bind_data = dict_entry_data(mat_base + ofs_p2m, i);
        if (pentry) {
            uint32_t p_addr = ((uint32_t)rd16(pentry) << 3) + pltt_vram_base;
            uint16_t p_flag = rd16(pentry + 2u);
            uint16_t p_base = (uint16_t)((p_flag & 1u) ? (p_addr >> 3) : (p_addr >> 4));
            uint16_t list_ofs = rd16(bind_data);
            uint8_t  num_mats = bind_data[2];
            uint8_t  k;
            for (k = 0; k < num_mats; k++) {
                uint8_t mid = mat_base[list_ofs + k];
                uint32_t m_off = rd32(dict_entry_data(mat_base + 4u, mid));
                uint8_t *md = mat_base + m_off;
                md[0x1Cu] = (uint8_t)(p_base & 0xFFu);
                md[0x1Du] = (uint8_t)((p_base >> 8) & 0xFFu);
            }
        }
    }
    return 1;
}

int NNS_G3dBindMdlSet(void *mdl_set_ptr, void *tex_blk_ptr) {
    uint8_t *set = (uint8_t *)mdl_set_ptr;
    uint32_t i, n;
    if (!set || !tex_blk_ptr) return 0;
    n = dict_count(set + 8u);
    for (i = 0; i < n; i++) {
        uint32_t m_off = rd32(dict_entry_data(set + 8u, i));
        NNS_G3dBindMdlTex(set + m_off, tex_blk_ptr);
        NNS_G3dBindMdlPltt(set + m_off, tex_blk_ptr);
    }
    return 1;
}

void NNS_G3dResDefaultSetup(void *res) {
    uint8_t *tb = find_tex_block(res);
    if (!tb) {
        return;
    }
    uint32_t tex_sz  = (uint32_t)rd16(tb + 0x0Cu) << 3;
    uint32_t pltt_sz = (uint32_t)rd16(tb + 0x30u) << 3;
    if (tex_sz > 0u) {
        uint32_t tkey = NNS_GfdAllocTexVram(tex_sz, 0, 0);
        wr32(tb + 0x08u, tkey);
        NNS_G3dTexLoad(tb, 1);
    }
    if (pltt_sz > 0u) {
        uint32_t pkey = NNS_GfdAllocPlttVram(pltt_sz, 0, 0);
        wr32(tb + 0x2Cu, pkey);
        NNS_G3dPlttLoad(tb, 1);
    }
    if (memcmp(res, "BMD0", 4) == 0) {
        uint8_t *set = NNS_G3dGetMdlSet(res);
        if (set && set != g_dummy_mdl_set) {
            NNS_G3dBindMdlSet(set, tb);
        }
    }
}

/* ---- Animation Objects & RenderObj Attachment ---- */

void *NNS_G3dGetAnmByIdx(void *res_ptr, int32_t idx) {
    uint8_t *p = (uint8_t *)res_ptr;
    if (p && (memcmp(p, "BCA0", 4) == 0 || memcmp(p, "BMA0", 4) == 0 ||
              memcmp(p, "BTA0", 4) == 0 || memcmp(p, "BTP0", 4) == 0 ||
              memcmp(p, "BVA0", 4) == 0)) {
        uint16_t hdr_sz = rd16(p + 12u);
        uint32_t blk_off = rd32(p + hdr_sz);
        uint8_t *blk = p + blk_off;
        uint8_t count = blk[9];
        if (idx >= 0 && idx < (int32_t)count) {
            uint16_t ofs_entry = rd16(blk + 14u);
            uint16_t unit_sz = rd16(blk + 8u + ofs_entry);
            uint32_t anm_off = rd32(blk + 8u + ofs_entry + 4u + (uint32_t)idx * unit_sz);
            return (void *)(blk + anm_off);
        }
    }
    return (void *)g_dummy_anm_res;
}

void *NNS_G3dAllocAnmObj(void *alloc_ptr, void *anm, void *mdl) {
    AllocObj *a = (AllocObj *)alloc_ptr;
    void *obj;
    (void)anm; (void)mdl;
    if (a && a->pFunc && a->pFunc->pfAlloc) {
        obj = a->pFunc->pfAlloc(a, sizeof(G3dAnmObj));
    } else {
        obj = calloc(1, sizeof(G3dAnmObj));
    }
    if (obj) {
        memset(obj, 0, sizeof(G3dAnmObj));
    }
    return obj;
}

void NNS_G3dFreeAnmObj(void *alloc_ptr, void *obj) {
    AllocObj *a = (AllocObj *)alloc_ptr;
    if (!obj) return;
    if (a && a->pFunc && a->pFunc->pfFree) {
        a->pFunc->pfFree(a, obj);
    } else {
        free(obj);
    }
}

void NNS_G3dAnmObjInit(void *obj_ptr, void *anm_ptr, void *mdl_ptr, void *tex_ptr) {
    G3dAnmObj *obj = (G3dAnmObj *)obj_ptr;
    const uint8_t *anm = (const uint8_t *)anm_ptr;
    const uint8_t *mdl = (const uint8_t *)mdl_ptr;
    if (!obj) return;
    memset(obj, 0, sizeof(*obj));
    obj->frame = 0;
    obj->ratio = 0x1000;
    obj->resAnm = anm_ptr;
    obj->resTex = tex_ptr;
    if (anm && mdl && anm[0] == 'J') {
        uint8_t mdl_nodes = mdl[23]; /* NNSG3dResMdlInfo::numNode */
        uint16_t anm_nodes = rd16(anm + 6u);
        uint32_t i, n = mdl_nodes < 64u ? mdl_nodes : 64u;
        obj->numMapData = (uint8_t)n;
        for (i = 0; i < n; i++) {
            if (i < anm_nodes) {
                obj->mapData[i] = (uint16_t)(0x0100u | (i & 0xFFu));
            } else {
                obj->mapData[i] = 0u;
            }
        }
    }
}

void NNS_G3dRenderObjInit(void *rdr_ptr, void *mdl_ptr) {
    G3dRenderObj *ro = (G3dRenderObj *)rdr_ptr;
    if (!ro) return;
    memset(ro, 0, 0x54u);
    ro->resMdl = (uint8_t *)mdl_ptr;
}

static void add_anm_list(G3dAnmObj **head, G3dAnmObj *obj) {
    G3dAnmObj *cur = *head;
    if (!obj) return;
    while (cur) {
        if (cur == obj) return; /* already attached */
        cur = cur->next;
    }
    obj->next = *head;
    *head = obj;
}

static void remove_anm_list(G3dAnmObj **head, G3dAnmObj *obj) {
    G3dAnmObj **pp = head;
    if (!obj) return;
    while (*pp) {
        if (*pp == obj) {
            *pp = obj->next;
            obj->next = 0;
            return;
        }
        pp = &((*pp)->next);
    }
}

void NNS_G3dRenderObjAddAnmObj(void *r_ptr, void *anm_ptr) {
    G3dRenderObj *ro = (G3dRenderObj *)r_ptr;
    G3dAnmObj *anm = (G3dAnmObj *)anm_ptr;
    const uint8_t *res;
    if (!ro || !anm || !anm->resAnm) return;
    res = (const uint8_t *)anm->resAnm;
    if (res[0] == 'J') {
        add_anm_list(&ro->anmJnt, anm);
    } else if (res[0] == 'M') {
        add_anm_list(&ro->anmMat, anm);
    } else if (res[0] == 'V') {
        add_anm_list(&ro->anmVis, anm);
    }
}

void NNS_G3dRenderObjRemoveAnmObj(void *r_ptr, void *anm_ptr) {
    G3dRenderObj *ro = (G3dRenderObj *)r_ptr;
    G3dAnmObj *anm = (G3dAnmObj *)anm_ptr;
    if (!ro || !anm) return;
    remove_anm_list(&ro->anmJnt, anm);
    remove_anm_list(&ro->anmMat, anm);
    remove_anm_list(&ro->anmVis, anm);
}

/* ---- MDL0 Node Rest-Pose & BCA0 Joint Animation Decoder ---- */

/* Exact NitroSystem pivot matrix index lookup table (data_020c7e40) */
static const uint8_t k_pivot_lut[9][4] = {
    { 4, 5, 7, 8 }, /* pivot 0 (0,0) */
    { 3, 5, 6, 8 }, /* pivot 1 (0,1) */
    { 3, 4, 6, 7 }, /* pivot 2 (0,2) */
    { 1, 2, 7, 8 }, /* pivot 3 (1,0) */
    { 0, 2, 6, 8 }, /* pivot 4 (1,1) */
    { 0, 1, 6, 7 }, /* pivot 5 (1,2) */
    { 1, 2, 4, 5 }, /* pivot 6 (2,0) */
    { 0, 2, 3, 5 }, /* pivot 7 (2,1) */
    { 0, 1, 3, 4 }, /* pivot 8 (2,2) */
};

typedef struct {
    uint32_t flag;       /* bit0=SCALE_ONE, bit1=ROT_ZERO, bit2=TRANS_ZERO */
    int32_t  s[3];
    int32_t  invS[3];
    int32_t  rot[9];
    int32_t  trans[3];
} JntSrt;

static void jnt_set_identity(JntSrt *r) {
    memset(r, 0, sizeof(*r));
    r->flag = 7u;
    r->s[0] = r->s[1] = r->s[2] = 0x1000;
    r->invS[0] = r->invS[1] = r->invS[2] = 0x1000;
    r->rot[0] = r->rot[4] = r->rot[8] = 0x1000;
}

static void vec3_norm_fx32(int32_t v[3]) {
    double x = (double)v[0], y = (double)v[1], z = (double)v[2];
    double len = sqrt(x * x + y * y + z * z);
    if (len > 1e-6) {
        double sc = 4096.0 / len;
        v[0] = (int32_t)(x * sc);
        v[1] = (int32_t)(y * sc);
        v[2] = (int32_t)(z * sc);
    }
}

static void vec3_cross_fx32(const int32_t a[3], const int32_t b[3], int32_t out[3]) {
    out[0] = (int32_t)(((int64_t)a[1] * b[2] - (int64_t)a[2] * b[1]) >> 12);
    out[1] = (int32_t)(((int64_t)a[2] * b[0] - (int64_t)a[0] * b[2]) >> 12);
    out[2] = (int32_t)(((int64_t)a[0] * b[1] - (int64_t)a[1] * b[0]) >> 12);
}

static const uint8_t *get_mdl_node_data(const uint8_t *mdl, uint32_t node_id) {
    const uint8_t *node_dict = mdl + 0x40u;
    uint32_t ofs = rd32(dict_entry_data(node_dict, node_id));
    return node_dict + ofs;
}

static void decode_model_node_srt(const uint8_t *mdl, uint32_t node_id, JntSrt *out) {
    const uint8_t *nd = get_mdl_node_data(mdl, node_id);
    uint16_t flag = rd16(nd);
    const uint8_t *p = nd + 4u;

    jnt_set_identity(out);
    out->flag = 0u;

    if (flag & 1u) {
        out->flag |= 4u; /* TRANS_ZERO */
    } else {
        out->trans[0] = rds32(p + 0u);
        out->trans[1] = rds32(p + 4u);
        out->trans[2] = rds32(p + 8u);
        p += 12u;
    }

    if (flag & 2u) {
        out->flag |= 2u; /* ROT_ZERO */
    } else if (flag & 8u) {
        uint32_t pivot = (uint32_t)((flag >> 4) & 0xFu);
        int32_t a = rds16(p + 0u);
        int32_t b = rds16(p + 2u);
        p += 4u;
        memset(out->rot, 0, sizeof(out->rot));
        if (pivot < 9u) {
            out->rot[pivot] = (flag & 0x100u) ? -0x1000 : 0x1000;
            out->rot[k_pivot_lut[pivot][0]] = a;
            out->rot[k_pivot_lut[pivot][1]] = b;
            out->rot[k_pivot_lut[pivot][2]] = (flag & 0x200u) ? -b : b;
            out->rot[k_pivot_lut[pivot][3]] = (flag & 0x400u) ? -a : a;
        }
    } else {
        out->rot[0] = rds16(nd + 2u);
        out->rot[1] = rds16(p + 0u);  out->rot[2] = rds16(p + 2u);
        out->rot[3] = rds16(p + 4u);  out->rot[4] = rds16(p + 6u);
        out->rot[5] = rds16(p + 8u);  out->rot[6] = rds16(p + 10u);
        out->rot[7] = rds16(p + 12u); out->rot[8] = rds16(p + 14u);
        p += 16u;
    }

    if (flag & 4u) {
        out->flag |= 1u; /* SCALE_ONE */
    } else {
        out->s[0] = rds32(p + 0u);    out->s[1] = rds32(p + 4u);    out->s[2] = rds32(p + 8u);
        out->invS[0] = rds32(p + 12u); out->invS[1] = rds32(p + 16u); out->invS[2] = rds32(p + 20u);
    }
}

/* Exact NitroSystem BCA0 rotation lookup (Rot3 pivot or Rot5 packed 3x3) */
static int bca_rot_from_idx(int32_t rot[9], const uint8_t *data3, const uint8_t *data5, uint32_t idx) {
    if (idx & 0x8000u) {
        const uint8_t *p = data3 + (idx & 0x7FFFu) * 6u;
        uint16_t flg = rd16(p + 0u);
        int32_t a = rds16(p + 2u);
        int32_t b = rds16(p + 4u);
        uint32_t sel = flg & 0xFu;
        memset(rot, 0, 36);
        if (sel < 9u) {
            rot[sel] = (flg & 0x10u) ? -0x1000 : 0x1000;
            rot[k_pivot_lut[sel][0]] = a;
            rot[k_pivot_lut[sel][1]] = b;
            rot[k_pivot_lut[sel][2]] = (flg & 0x20u) ? -b : b;
            rot[k_pivot_lut[sel][3]] = (flg & 0x40u) ? -a : a;
        }
        return 0; /* row 2 already populated */
    } else {
        const uint8_t *p = data5 + (idx & 0x7FFFu) * 10u;
        int16_t p0 = rds16(p + 0u), p1 = rds16(p + 2u), p2 = rds16(p + 4u), p3 = rds16(p + 6u), p4 = rds16(p + 8u);
        int32_t acc;
        rot[4] = p4 >> 3; acc = p4 & 7;
        rot[0] = p0 >> 3; acc = (acc << 3) | (p0 & 7);
        rot[1] = p1 >> 3; acc = (acc << 3) | (p1 & 7);
        rot[2] = p2 >> 3; acc = (acc << 3) | (p2 & 7);
        rot[3] = p3 >> 3; acc = (acc << 3) | (p3 & 7);
        rot[5] = (acc << 19) >> 19;
        vec3_cross_fx32(&rot[0], &rot[3], &rot[6]);
        return 1;
    }
}

static int32_t bca_sample_scalar(const uint8_t *anm, uint32_t info, uint32_t offset, uint32_t frame) {
    const uint8_t *arr = anm + offset;
    int is16 = (info & 0x20000000u) != 0u;
    uint32_t last_interp = (info >> 16) & 0x1FFFu;
    uint32_t idx = frame;
    int32_t v0, v1;

    if ((info & 0xC0000000u) == 0u) {
        return is16 ? (int32_t)rds16(arr + idx * 2u) : rds32(arr + idx * 4u);
    }
    if (info & 0x40000000u) { /* step 2 */
        if ((frame & 1u) == 0u) {
            idx = frame >> 1;
            return is16 ? (int32_t)rds16(arr + idx * 2u) : rds32(arr + idx * 4u);
        }
        if (frame > last_interp) {
            idx = (last_interp >> 1) + 1u;
            return is16 ? (int32_t)rds16(arr + idx * 2u) : rds32(arr + idx * 4u);
        }
        idx = frame >> 1;
        v0 = is16 ? (int32_t)rds16(arr + idx * 2u) : rds32(arr + idx * 4u);
        v1 = is16 ? (int32_t)rds16(arr + (idx + 1u) * 2u) : rds32(arr + (idx + 1u) * 4u);
        return (int32_t)(((int64_t)v0 + (int64_t)v1) >> 1);
    } else { /* step 4 */
        uint32_t rem = frame & 3u;
        if (rem == 0u) {
            idx = frame >> 2;
            return is16 ? (int32_t)rds16(arr + idx * 2u) : rds32(arr + idx * 4u);
        }
        if (frame > last_interp) {
            idx = (last_interp >> 2) + rem;
            return is16 ? (int32_t)rds16(arr + idx * 2u) : rds32(arr + idx * 4u);
        }
        idx = frame >> 2;
        v0 = is16 ? (int32_t)rds16(arr + idx * 2u) : rds32(arr + idx * 4u);
        v1 = is16 ? (int32_t)rds16(arr + (idx + 1u) * 2u) : rds32(arr + (idx + 1u) * 4u);
        if (rem == 2u) return (int32_t)(((int64_t)v0 + (int64_t)v1) >> 1);
        if (rem == 1u) return (int32_t)(((int64_t)v0 * 3 + (int64_t)v1) >> 2);
        return (int32_t)(((int64_t)v0 + (int64_t)v1 * 3) >> 2);
    }
}

static void bca_sample_scale(const uint8_t *anm, uint32_t info, uint32_t offset, uint32_t frame, int32_t *out_s, int32_t *out_inv) {
    const uint8_t *arr = anm + offset;
    int is16 = (info & 0x20000000u) != 0u;
    uint32_t stride = is16 ? 4u : 8u;
    uint32_t last_interp = (info >> 16) & 0x1FFFu;
    uint32_t idx = frame, idx1 = frame;
    int w0 = 4, w1 = 0;

    if (info & 0xC0000000u) {
        if (info & 0x40000000u) {
            if ((frame & 1u) == 0u) { idx = frame >> 1; }
            else if (frame > last_interp) { idx = (last_interp >> 1) + 1u; }
            else { idx = frame >> 1; idx1 = idx + 1u; w0 = 2; w1 = 2; }
        } else {
            uint32_t rem = frame & 3u;
            if (rem == 0u) { idx = frame >> 2; }
            else if (frame > last_interp) { idx = (last_interp >> 2) + rem; }
            else { idx = frame >> 2; idx1 = idx + 1u; w0 = 4 - (int)rem; w1 = (int)rem; }
        }
    }
    int32_t s0 = is16 ? (int32_t)rds16(arr + idx * stride)      : rds32(arr + idx * stride);
    int32_t i0 = is16 ? (int32_t)rds16(arr + idx * stride + 2u) : rds32(arr + idx * stride + 4u);
    if (w1 == 0) {
        *out_s = s0; *out_inv = i0;
    } else {
        int32_t s1 = is16 ? (int32_t)rds16(arr + idx1 * stride)      : rds32(arr + idx1 * stride);
        int32_t i1 = is16 ? (int32_t)rds16(arr + idx1 * stride + 2u) : rds32(arr + idx1 * stride + 4u);
        *out_s   = (int32_t)(((int64_t)s0 * w0 + (int64_t)s1 * w1) >> 2);
        *out_inv = (int32_t)(((int64_t)i0 * w0 + (int64_t)i1 * w1) >> 2);
    }
}

static void bca_sample_rot(const uint8_t *anm, uint32_t info, uint32_t offset, uint32_t frame, int32_t rot[9]) {
    const uint8_t *data3 = anm + rd32(anm + 0x0Cu);
    const uint8_t *data5 = anm + rd32(anm + 0x10u);
    const uint8_t *arr = anm + offset;
    uint32_t last_interp = (info >> 16) & 0x1FFFu;
    uint32_t idx0 = frame, idx1 = frame;
    int w0 = 4, w1 = 0;

    if (info & 0xC0000000u) {
        if (info & 0x40000000u) {
            if ((frame & 1u) == 0u) { idx0 = frame >> 1; }
            else if (frame > last_interp) { idx0 = (last_interp >> 1) + 1u; }
            else { idx0 = frame >> 1; idx1 = idx0 + 1u; w0 = 2; w1 = 2; }
        } else {
            uint32_t rem = frame & 3u;
            if (rem == 0u) { idx0 = frame >> 2; }
            else if (frame > last_interp) { idx0 = (last_interp >> 2) + rem; }
            else { idx0 = frame >> 2; idx1 = idx0 + 1u; w0 = 4 - (int)rem; w1 = (int)rem; }
        }
    }

    if (w1 == 0) {
        bca_rot_from_idx(rot, data3, data5, rd16(arr + idx0 * 2u));
    } else {
        int32_t r0[9], r1[9];
        int k;
        bca_rot_from_idx(r0, data3, data5, rd16(arr + idx0 * 2u));
        bca_rot_from_idx(r1, data3, data5, rd16(arr + idx1 * 2u));
        for (k = 0; k < 6; k++) {
            rot[k] = r0[k] * w0 + r1[k] * w1;
        }
        vec3_norm_fx32(&rot[0]);
        vec3_norm_fx32(&rot[3]);
        vec3_cross_fx32(&rot[0], &rot[3], &rot[6]);
    }
}

static void eval_bca_node(const uint8_t *mdl, uint32_t node_id, const uint8_t *anm, uint32_t data_idx, int32_t frame_fx, JntSrt *out) {
    uint16_t num_frames = rd16(anm + 4u);
    uint32_t frame = (frame_fx > 0) ? (uint32_t)(frame_fx >> 12) : 0u;
    if (num_frames > 0u && frame >= num_frames) {
        frame = (uint32_t)(num_frames - 1u);
    }
    uint16_t tag_ofs = rd16(anm + 0x14u + data_idx * 2u);
    const uint8_t *pTag = anm + tag_ofs;
    uint32_t tag = rd32(pTag);
    const uint8_t *p = pTag + 4u;

    jnt_set_identity(out);
    if (tag & 1u) {
        out->flag = 7u;
        return;
    }
    out->flag = 0u;

    /* Translation */
    if ((tag & 6u) == 0u) {
        int axis;
        for (axis = 0; axis < 3; axis++) {
            if ((tag & (8u << axis)) == 0u) {
                out->trans[axis] = bca_sample_scalar(anm, rd32(p), rd32(p + 4u), frame);
                p += 8u;
            } else {
                out->trans[axis] = rds32(p);
                p += 4u;
            }
        }
    } else if (tag & 2u) {
        out->flag |= 4u;
    } else {
        JntSrt rest;
        decode_model_node_srt(mdl, node_id, &rest);
        if (rest.flag & 4u) out->flag |= 4u;
        else memcpy(out->trans, rest.trans, 12);
    }

    /* Rotation */
    if ((tag & 0xC0u) == 0u) {
        if ((tag & 0x100u) == 0u) {
            bca_sample_rot(anm, rd32(p), rd32(p + 4u), frame, out->rot);
            p += 8u;
        } else {
            const uint8_t *data3 = anm + rd32(anm + 0x0Cu);
            const uint8_t *data5 = anm + rd32(anm + 0x10u);
            bca_rot_from_idx(out->rot, data3, data5, rd32(p));
            p += 4u;
        }
    } else if (tag & 0x40u) {
        out->flag |= 2u;
    } else {
        JntSrt rest;
        decode_model_node_srt(mdl, node_id, &rest);
        if (rest.flag & 2u) out->flag |= 2u;
        else memcpy(out->rot, rest.rot, 36);
    }

    /* Scale */
    if ((tag & 0x600u) == 0u) {
        int axis;
        for (axis = 0; axis < 3; axis++) {
            if ((tag & (0x800u << axis)) == 0u) {
                bca_sample_scale(anm, rd32(p), rd32(p + 4u), frame, &out->s[axis], &out->invS[axis]);
                p += 8u;
            } else {
                out->s[axis] = rds32(p);
                out->invS[axis] = rds32(p + 4u);
                p += 8u;
            }
        }
    } else if (tag & 0x200u) {
        out->flag |= 1u;
    } else {
        JntSrt rest;
        decode_model_node_srt(mdl, node_id, &rest);
        if (rest.flag & 1u) out->flag |= 1u;
        else {
            memcpy(out->s, rest.s, 12);
            memcpy(out->invS, rest.invS, 12);
        }
    }
}

/* Blend all active BCA0 animations attached to ro->anmJnt for node_id */
static int eval_blended_jnt_anm(const G3dRenderObj *ro, uint32_t node_id, JntSrt *out) {
    const G3dAnmObj *a = ro->anmJnt;
    int32_t sum_ratio = 0;
    int count = 0;
    const G3dAnmObj *single = 0;

    while (a) {
        if (a->resAnm && a->ratio > 0 && node_id < a->numMapData && (a->mapData[node_id] & 0x100u)) {
            sum_ratio += a->ratio;
            single = a;
            count++;
        }
        a = a->next;
    }
    if (count == 0 || sum_ratio <= 0) {
        return 0;
    }
    if (count == 1) {
        eval_bca_node(ro->resMdl, node_id, (const uint8_t *)single->resAnm, single->mapData[node_id] & 0xFFu, single->frame, out);
        return 1;
    }

    double t_acc[3] = { 0, 0, 0 };
    double s_acc[3] = { 0, 0, 0 };
    double is_acc[3] = { 0, 0, 0 };
    double r_acc[9] = { 0 };
    int all_t_zero = 1, all_r_zero = 1, all_s_one = 1;
    double inv_sum = 1.0 / (double)sum_ratio;

    a = ro->anmJnt;
    while (a) {
        if (a->resAnm && a->ratio > 0 && node_id < a->numMapData && (a->mapData[node_id] & 0x100u)) {
            JntSrt cur;
            double w = (double)a->ratio * inv_sum;
            int k;
            eval_bca_node(ro->resMdl, node_id, (const uint8_t *)a->resAnm, a->mapData[node_id] & 0xFFu, a->frame, &cur);
            if (!(cur.flag & 4u)) all_t_zero = 0;
            if (!(cur.flag & 2u)) all_r_zero = 0;
            if (!(cur.flag & 1u)) all_s_one = 0;
            for (k = 0; k < 3; k++) {
                t_acc[k]  += ((cur.flag & 4u) ? 0.0    : (double)cur.trans[k]) * w;
                s_acc[k]  += ((cur.flag & 1u) ? 4096.0 : (double)cur.s[k])     * w;
                is_acc[k] += ((cur.flag & 1u) ? 4096.0 : (double)cur.invS[k])  * w;
            }
            for (k = 0; k < 9; k++) {
                double rv = (cur.flag & 2u) ? ((k == 0 || k == 4 || k == 8) ? 4096.0 : 0.0) : (double)cur.rot[k];
                r_acc[k] += rv * w;
            }
        }
        a = a->next;
    }

    jnt_set_identity(out);
    out->flag = (all_s_one ? 1u : 0u) | (all_r_zero ? 2u : 0u) | (all_t_zero ? 4u : 0u);
    if (!all_t_zero) {
        out->trans[0] = (int32_t)t_acc[0];
        out->trans[1] = (int32_t)t_acc[1];
        out->trans[2] = (int32_t)t_acc[2];
    }
    if (!all_s_one) {
        out->s[0] = (int32_t)s_acc[0]; out->s[1] = (int32_t)s_acc[1]; out->s[2] = (int32_t)s_acc[2];
        out->invS[0] = (int32_t)is_acc[0]; out->invS[1] = (int32_t)is_acc[1]; out->invS[2] = (int32_t)is_acc[2];
    }
    if (!all_r_zero) {
        int k;
        for (k = 0; k < 9; k++) out->rot[k] = (int32_t)r_acc[k];
        vec3_norm_fx32(&out->rot[0]);
        vec3_norm_fx32(&out->rot[3]);
        vec3_cross_fx32(&out->rot[0], &out->rot[3], &out->rot[6]);
    }
    return 1;
}

/* ---- SBC Bytecode Executor (`NNS_G3dDraw`) ---- */

void NNS_G3dDraw(void *ro_ptr) {
    G3dRenderObj *ro = (G3dRenderObj *)ro_ptr;
    const uint8_t *mdl;
    const uint8_t *sbc;
    const uint8_t *mat_base;
    const uint8_t *shp_base;
    int32_t pos_scale, inv_pos_scale;
    uint8_t scaling_rule;
    int cur_vis = 1;
    int32_t node_inv_scale[64][3];
    uint8_t node_scale_one[64];
    int guard = 0;
    int i;

    if (!ro || !ro->resMdl) {
        return;
    }
    mdl = ro->resMdl;
    sbc = mdl + rd32(mdl + 4u);
    mat_base = mdl + rd32(mdl + 8u);
    shp_base = mdl + rd32(mdl + 12u);
    scaling_rule = mdl[21];
    pos_scale = rds32(mdl + 28u);
    inv_pos_scale = rds32(mdl + 32u);

    for (i = 0; i < 64; i++) {
        node_scale_one[i] = 1;
        node_inv_scale[i][0] = node_inv_scale[i][1] = node_inv_scale[i][2] = 0x1000;
    }

    while (guard++ < 4096) {
        uint8_t op = sbc[0];
        uint8_t cmd = op & 0x1Fu;
        uint8_t flg = (op >> 5) & 7u;

        switch (cmd) {
            case 0u: /* NOP */
                sbc += 1;
                break;

            case 1u: /* RET */
                return;

            case 2u: /* NODE */
                cur_vis = (sbc[2] != 0u) ? 1 : 0;
                sbc += 3;
                break;

            case 3u: { /* MTX */
                uint32_t idx = sbc[1];
                gpu3d_exec_cmd(0x14, &idx, 1);
                sbc += 2;
                break;
            }

            case 4u: { /* MAT */
                uint32_t mat_id = sbc[1];
                if (cur_vis) {
                    uint32_t m_off = rd32(dict_entry_data(mat_base + 4u, mat_id));
                    const uint8_t *md = mat_base + m_off;
                    uint32_t dif_amb   = rd32(md + 0x04u);
                    uint32_t spe_emi   = rd32(md + 0x08u);
                    uint32_t poly_attr = rd32(md + 0x0Cu);
                    uint32_t poly_mask = rd32(md + 0x10u);
                    uint32_t tex_param = rd32(md + 0x14u);
                    uint32_t tex_mask  = rd32(md + 0x18u);
                    uint32_t pltt_base = (uint32_t)rd16(md + 0x1Cu);
                    uint32_t final_pa = (glb_ptr()->prmPolygonAttr & ~poly_mask) | (poly_attr & poly_mask);
                    uint32_t final_tp = (glb_ptr()->prmTexImage & ~tex_mask) | (tex_param & tex_mask);

                    gpu3d_exec_cmd(0x30, &dif_amb, 1);
                    gpu3d_exec_cmd(0x31, &spe_emi, 1);
                    gpu3d_exec_cmd(0x29, &final_pa, 1);
                    gpu3d_exec_cmd(0x2A, &final_tp, 1);
                    if ((final_tp >> 26) & 7u) {
                        gpu3d_exec_cmd(0x2B, &pltt_base, 1);
                    }
                }
                sbc += 2;
                break;
            }

            case 5u: { /* SHP */
                uint32_t shp_id = sbc[1];
                if (cur_vis) {
                    uint32_t s_off = rd32(dict_entry_data(shp_base, shp_id));
                    const uint8_t *sd = shp_base + s_off;
                    uint32_t ofs_dl = rd32(sd + 0x08u);
                    uint32_t sz_dl  = rd32(sd + 0x0Cu);
                    gpu3d_exec_dl((const uint32_t *)(sd + ofs_dl), sz_dl);
                }
                sbc += 2;
                break;
            }

            case 6u: { /* NODEDESC */
                uint32_t node_id = sbc[1];
                uint32_t parent_id = sbc[2];
                uint8_t  node_flags = sbc[3];
                uint32_t cmd_len = 4u;
                JntSrt srt;

                if (flg == 2u) { /* restore from sbc[4] */
                    uint32_t src = sbc[4];
                    gpu3d_exec_cmd(0x14, &src, 1);
                    cmd_len = 5u;
                } else if (flg == 3u) { /* store to sbc[4], restore from sbc[5] */
                    uint32_t src = sbc[5];
                    gpu3d_exec_cmd(0x14, &src, 1);
                    cmd_len = 6u;
                } else if (flg == 1u) {
                    cmd_len = 5u;
                }

                if (!eval_blended_jnt_anm(ro, node_id, &srt)) {
                    decode_model_node_srt(mdl, node_id, &srt);
                }

                if (node_id < 64u) {
                    if (srt.flag & 1u) {
                        node_scale_one[node_id] = 1;
                        node_inv_scale[node_id][0] = node_inv_scale[node_id][1] = node_inv_scale[node_id][2] = 0x1000;
                    } else {
                        node_scale_one[node_id] = 0;
                        node_inv_scale[node_id][0] = srt.invS[0];
                        node_inv_scale[node_id][1] = srt.invS[1];
                        node_inv_scale[node_id][2] = srt.invS[2];
                    }
                }

                /* Emit joint SRT (Maya SSC when scaling_rule == 1) */
                {
                    int emit_trans = ((srt.flag & 4u) == 0u);
                    int emit_rot   = ((srt.flag & 2u) == 0u);
                    int emit_scale = ((srt.flag & 1u) == 0u);
                    int apply_ssc  = (scaling_rule == 1u && (node_flags & 1u) && parent_id < 64u && !node_scale_one[parent_id]);

                    if (apply_ssc) {
                        if (emit_trans) {
                            gpu3d_exec_cmd(0x1C, (const uint32_t *)srt.trans, 3);
                            emit_trans = 0;
                        }
                        gpu3d_exec_cmd(0x1B, (const uint32_t *)node_inv_scale[parent_id], 3);
                    }
                    if (emit_rot) {
                        if (emit_trans) {
                            int32_t m43[12];
                            memcpy(&m43[0], srt.rot, 36);
                            m43[9]  = srt.trans[0];
                            m43[10] = srt.trans[1];
                            m43[11] = srt.trans[2];
                            gpu3d_exec_cmd(0x19, (const uint32_t *)m43, 12);
                        } else {
                            gpu3d_exec_cmd(0x1A, (const uint32_t *)srt.rot, 9);
                        }
                    } else if (emit_trans) {
                        gpu3d_exec_cmd(0x1C, (const uint32_t *)srt.trans, 3);
                    }
                    if (emit_scale) {
                        gpu3d_exec_cmd(0x1B, (const uint32_t *)srt.s, 3);
                    }
                }

                if (flg == 1u || flg == 3u) {
                    uint32_t dst = sbc[4];
                    gpu3d_exec_cmd(0x13, &dst, 1);
                }
                sbc += cmd_len;
                break;
            }

            case 7u: /* BB */
            case 8u: /* BBY */
                sbc += 2u + ((flg & 1u) ? 1u : 0u) + ((flg & 2u) ? 1u : 0u);
                break;

            case 9u: /* NODEMIX */
                sbc += 3u + (uint32_t)sbc[2] * 3u;
                break;

            case 10u: { /* CALLDL */
                int32_t rel = rds32(sbc + 1u);
                uint32_t sz = rd32(sbc + 5u);
                if (cur_vis) {
                    gpu3d_exec_dl((const uint32_t *)(sbc + rel), sz);
                }
                sbc += 9;
                break;
            }

            case 11u: { /* POSSCALE */
                int32_t sc = (flg == 0u) ? pos_scale : inv_pos_scale;
                int32_t sv[3] = { sc, sc, sc };
                gpu3d_exec_cmd(0x1B, (const uint32_t *)sv, 3);
                sbc += 1;
                break;
            }

            case 12u: /* ENVMAP */
            case 13u: /* PRJMAP */
                sbc += 3;
                break;

            default:
                return;
        }
    }
}

/* ---- Internal NNS_G3d callback tables (referenced by web_relocs.c) ---- */

int32_t NNS_G3dFuncBlendJntDefault(void *r, const void *a, uint32_t n) { (void)r; (void)a; (void)n; return 0; }
int32_t NNS_G3dFuncBlendMatDefault(void *r, const void *a, uint32_t n) { (void)r; (void)a; (void)n; return 0; }
int32_t NNS_G3dFuncBlendVisDefault(void *r, void *a, uint32_t n)       { (void)r; (void)a; (void)n; return 0; }

#define G3D_STUB_VOID(name) void name(void) {}
G3D_STUB_VOID(NNSi_G3dAnmCalcNsBca)
G3D_STUB_VOID(NNSi_G3dAnmCalcNsBma)
G3D_STUB_VOID(NNSi_G3dAnmCalcNsBta)
G3D_STUB_VOID(NNSi_G3dAnmCalcNsBtp)
G3D_STUB_VOID(NNSi_G3dAnmCalcNsBva)
G3D_STUB_VOID(NNSi_G3dAnmObjInitNsBca)
G3D_STUB_VOID(NNSi_G3dAnmObjInitNsBma)
G3D_STUB_VOID(NNSi_G3dAnmObjInitNsBta)
G3D_STUB_VOID(NNSi_G3dAnmObjInitNsBtp)
G3D_STUB_VOID(NNSi_G3dAnmObjInitNsBva)
G3D_STUB_VOID(NNSi_G3dCalcTexMtx3dsMax_Identity)
G3D_STUB_VOID(NNSi_G3dCalcTexMtx3dsMax_R)
G3D_STUB_VOID(NNSi_G3dCalcTexMtx3dsMax_RT)
G3D_STUB_VOID(NNSi_G3dCalcTexMtx3dsMax_S)
G3D_STUB_VOID(NNSi_G3dCalcTexMtx3dsMax_SR)
G3D_STUB_VOID(NNSi_G3dCalcTexMtx3dsMax_SRT)
G3D_STUB_VOID(NNSi_G3dCalcTexMtx3dsMax_ST)
G3D_STUB_VOID(NNSi_G3dCalcTexMtx3dsMax_T)
G3D_STUB_VOID(NNSi_G3dCalcTexMtxMaya_Identity)
G3D_STUB_VOID(NNSi_G3dCalcTexMtxMaya_R)
G3D_STUB_VOID(NNSi_G3dCalcTexMtxMaya_RT)
G3D_STUB_VOID(NNSi_G3dCalcTexMtxMaya_S)
G3D_STUB_VOID(NNSi_G3dCalcTexMtxMaya_SR)
G3D_STUB_VOID(NNSi_G3dCalcTexMtxMaya_SRT)
G3D_STUB_VOID(NNSi_G3dCalcTexMtxMaya_ST)
G3D_STUB_VOID(NNSi_G3dCalcTexMtxMaya_T)
G3D_STUB_VOID(NNSi_G3dCalcTexMtxXsi_Identity)
G3D_STUB_VOID(NNSi_G3dCalcTexMtxXsi_R)
G3D_STUB_VOID(NNSi_G3dCalcTexMtxXsi_RT)
G3D_STUB_VOID(NNSi_G3dCalcTexMtxXsi_S)
G3D_STUB_VOID(NNSi_G3dCalcTexMtxXsi_SR)
G3D_STUB_VOID(NNSi_G3dCalcTexMtxXsi_SRT)
G3D_STUB_VOID(NNSi_G3dCalcTexMtxXsi_ST)
G3D_STUB_VOID(NNSi_G3dCalcTexMtxXsi_T)
G3D_STUB_VOID(NNSi_G3dFuncSbc_BB)
G3D_STUB_VOID(NNSi_G3dFuncSbc_BBY)
G3D_STUB_VOID(NNSi_G3dFuncSbc_CALLDL)
G3D_STUB_VOID(NNSi_G3dFuncSbc_ENVMAP)
G3D_STUB_VOID(NNSi_G3dFuncSbc_MAT)
G3D_STUB_VOID(NNSi_G3dFuncSbc_MAT_InternalDefault)
G3D_STUB_VOID(NNSi_G3dFuncSbc_MTX)
G3D_STUB_VOID(NNSi_G3dFuncSbc_NODE)
G3D_STUB_VOID(NNSi_G3dFuncSbc_NODEDESC)
G3D_STUB_VOID(NNSi_G3dFuncSbc_NODEMIX)
G3D_STUB_VOID(NNSi_G3dFuncSbc_NOP)
G3D_STUB_VOID(NNSi_G3dFuncSbc_POSSCALE)
G3D_STUB_VOID(NNSi_G3dFuncSbc_PRJMAP)
G3D_STUB_VOID(NNSi_G3dFuncSbc_RET)
G3D_STUB_VOID(NNSi_G3dFuncSbc_SHP)
G3D_STUB_VOID(NNSi_G3dFuncSbc_SHP_InternalDefault)
G3D_STUB_VOID(NNSi_G3dGetJointScaleBasic)
G3D_STUB_VOID(NNSi_G3dGetJointScaleMaya)
G3D_STUB_VOID(NNSi_G3dGetJointScaleSi3d)
G3D_STUB_VOID(NNSi_G3dSendJointSRTBasic)
G3D_STUB_VOID(NNSi_G3dSendJointSRTMaya)
G3D_STUB_VOID(NNSi_G3dSendJointSRTSi3d)
G3D_STUB_VOID(NNSi_G3dSendTexSRT3dsMax)
G3D_STUB_VOID(NNSi_G3dSendTexSRTMaya)
G3D_STUB_VOID(NNSi_G3dSendTexSRTSi3d)
G3D_STUB_VOID(NNSi_G3dSendTexSRTXsi)
