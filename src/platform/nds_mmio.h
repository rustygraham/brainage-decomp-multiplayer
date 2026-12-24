#ifndef BRAINAGE_WEB_NDS_MMIO_H
#define BRAINAGE_WEB_NDS_MMIO_H

/* Virtualized Nintendo DS ARM9 MMIO, Palette, VRAM, OAM, Shared RAM, and DTCM.
 *
 * Force-included via `-include src/platform/nds_mmio.h` before any game or
 * middleware TU so `sdk/hw_regs.h` binds its 9 `#ifndef`-guarded access
 * primitives (`NDS_REG*` and `NDS_MEM_*`) to real C arrays in WASM linear
 * memory without bulk-patching `src/decomp/`.
 *
 * Uses only built-in C types to avoid typedef collisions with legacy per-file
 * `u8`/`u16`/`u32` declarations across `src/decomp/`.
 */

#ifdef __cplusplus
extern "C" {
#endif

#define NDS_IO_SIZE       0x00002000U /* 0x04000000 .. 0x04001FFF */
#define NDS_PAL_SIZE      0x00000800U /* 0x05000000 .. 0x050007FF */
#define NDS_VRAM_SIZE     0x000A4000U /* 656 KiB total DS VRAM (Banks A..I) */
#define NDS_OAM_SIZE      0x00000800U /* 0x07000000 .. 0x070007FF */
#define NDS_SHARED_SIZE   0x00001000U /* 0x027FF000 .. 0x027FFFFF */
#define NDS_DTCM_SIZE     0x00004000U /* 0x027E0000 .. 0x027E3FFF */
#define NDS_TEX_VRAM_SIZE 0x00080000U /* 512 KiB dedicated 3D texture VRAM */
#define NDS_TEX_PLTT_SIZE 0x00018000U /* 96 KiB dedicated 3D texture palette VRAM */

/* Fixed non-overlapping default slices inside g_nds_vram[0xA4000] for M1.1.
 * Milestone 1.2's 2D PPU may refine bank-mapped translation using REG_VRAMCNT_*. */
#define NDS_VRAM_MAIN_BG_OFF   0x00000000U /* 256 KiB: 0x00000 .. 0x3FFFF */
#define NDS_VRAM_MAIN_BG_SIZE  0x00040000U
#define NDS_VRAM_SUB_BG_OFF    0x00040000U /* 128 KiB: 0x40000 .. 0x5FFFF */
#define NDS_VRAM_SUB_BG_SIZE   0x00020000U
#define NDS_VRAM_MAIN_OBJ_OFF  0x00060000U /* 128 KiB: 0x60000 .. 0x7FFFF */
#define NDS_VRAM_MAIN_OBJ_SIZE 0x00020000U
#define NDS_VRAM_SUB_OBJ_OFF   0x00080000U /* 128 KiB: 0x80000 .. 0x9FFFF */
#define NDS_VRAM_SUB_OBJ_SIZE  0x00020000U

extern unsigned char g_nds_io[NDS_IO_SIZE];
extern unsigned char g_nds_pal[NDS_PAL_SIZE];
extern unsigned char g_nds_vram[NDS_VRAM_SIZE];
extern unsigned char g_nds_oam[NDS_OAM_SIZE];
extern unsigned char g_nds_shared[NDS_SHARED_SIZE];
extern unsigned char g_nds_dtcm[NDS_DTCM_SIZE];
extern unsigned char g_nds_tex_vram[NDS_TEX_VRAM_SIZE];
extern unsigned char g_nds_tex_pltt[NDS_TEX_PLTT_SIZE];
extern unsigned char g_nds_unmapped_sink[16];

void nds_mmio_reset(void);

#ifdef __cplusplus
}
#endif

static inline void *nds_vram_translate(unsigned int addr) {
    if (addr >= 0x06800000U && addr < 0x06800000U + NDS_VRAM_SIZE) {
        return (void *)&g_nds_vram[addr - 0x06800000U];
    }
    if (addr >= 0x06600000U && addr < 0x06800000U) {
        unsigned int off = (addr - 0x06600000U) & (NDS_VRAM_SUB_OBJ_SIZE - 1U);
        return (void *)&g_nds_vram[NDS_VRAM_SUB_OBJ_OFF + off];
    }
    if (addr >= 0x06400000U && addr < 0x06600000U) {
        unsigned int off = (addr - 0x06400000U) & (NDS_VRAM_MAIN_OBJ_SIZE - 1U);
        return (void *)&g_nds_vram[NDS_VRAM_MAIN_OBJ_OFF + off];
    }
    if (addr >= 0x06200000U && addr < 0x06400000U) {
        unsigned int off = (addr - 0x06200000U) & (NDS_VRAM_SUB_BG_SIZE - 1U);
        return (void *)&g_nds_vram[NDS_VRAM_SUB_BG_OFF + off];
    }
    if (addr >= 0x06000000U && addr < 0x06200000U) {
        unsigned int off = (addr - 0x06000000U) & (NDS_VRAM_MAIN_BG_SIZE - 1U);
        return (void *)&g_nds_vram[NDS_VRAM_MAIN_BG_OFF + off];
    }
    return (void *)&g_nds_unmapped_sink[0];
}

static inline void *nds_hw_translate(unsigned int addr) {
    if (addr >= 0x04000000U && addr < 0x04000000U + NDS_IO_SIZE) {
        return (void *)&g_nds_io[addr - 0x04000000U];
    }
    if (addr >= 0x05000000U && addr < 0x05000000U + NDS_PAL_SIZE) {
        return (void *)&g_nds_pal[addr - 0x05000000U];
    }
    if (addr >= 0x06000000U && addr < 0x06800000U + NDS_VRAM_SIZE) {
        return nds_vram_translate(addr);
    }
    if (addr >= 0x07000000U && addr < 0x07000000U + NDS_OAM_SIZE) {
        return (void *)&g_nds_oam[addr - 0x07000000U];
    }
    if (addr >= 0x027FF000U && addr < 0x027FF000U + NDS_SHARED_SIZE) {
        return (void *)&g_nds_shared[addr - 0x027FF000U];
    }
    if (addr >= 0x027E0000U && addr < 0x027E0000U + NDS_DTCM_SIZE) {
        return (void *)&g_nds_dtcm[addr - 0x027E0000U];
    }
    return (void *)&g_nds_unmapped_sink[0];
}

/* Override the 9 `#ifndef`-guarded primitives in `src/decomp/include/sdk/hw_regs.h` */
#define NDS_REG32(addr)    (*(volatile unsigned int *)nds_hw_translate((unsigned int)(addr)))
#define NDS_REG16(addr)    (*(volatile unsigned short *)nds_hw_translate((unsigned int)(addr)))
#define NDS_REG8(addr)     (*(volatile unsigned char *)nds_hw_translate((unsigned int)(addr)))
#define NDS_MEM_PTR(addr)  (nds_hw_translate((unsigned int)(addr)))
#define NDS_MEM_U8(addr)   ((unsigned char *)nds_hw_translate((unsigned int)(addr)))
#define NDS_MEM_U16(addr)  ((unsigned short *)nds_hw_translate((unsigned int)(addr)))
#define NDS_MEM_U32(addr)  ((unsigned int *)nds_hw_translate((unsigned int)(addr)))
#define NDS_MEM_VU16(addr) ((volatile unsigned short *)nds_hw_translate((unsigned int)(addr)))
#define NDS_MEM_VU32(addr) ((volatile unsigned int *)nds_hw_translate((unsigned int)(addr)))

#endif /* BRAINAGE_WEB_NDS_MMIO_H */
