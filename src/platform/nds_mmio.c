#include "nds_mmio.h"
#include <string.h>

/* 4-byte aligned backing arrays for virtualized DS hardware memory regions. */
__attribute__((aligned(4))) unsigned char g_nds_io[NDS_IO_SIZE];
__attribute__((aligned(4))) unsigned char g_nds_pal[NDS_PAL_SIZE];
__attribute__((aligned(4))) unsigned char g_nds_vram[NDS_VRAM_SIZE];
__attribute__((aligned(4))) unsigned char g_nds_oam[NDS_OAM_SIZE];
__attribute__((aligned(4))) unsigned char g_nds_shared[NDS_SHARED_SIZE];
__attribute__((aligned(4))) unsigned char g_nds_dtcm[NDS_DTCM_SIZE];
__attribute__((aligned(4))) unsigned char g_nds_tex_vram[NDS_TEX_VRAM_SIZE];
__attribute__((aligned(4))) unsigned char g_nds_tex_pltt[NDS_TEX_PLTT_SIZE];
__attribute__((aligned(4))) unsigned char g_nds_unmapped_sink[16];

void nds_mmio_reset(void) {
    memset(g_nds_io, 0, sizeof(g_nds_io));
    memset(g_nds_pal, 0, sizeof(g_nds_pal));
    memset(g_nds_vram, 0, sizeof(g_nds_vram));
    memset(g_nds_oam, 0, sizeof(g_nds_oam));
    memset(g_nds_shared, 0, sizeof(g_nds_shared));
    memset(g_nds_dtcm, 0, sizeof(g_nds_dtcm));
    memset(g_nds_tex_vram, 0, sizeof(g_nds_tex_vram));
    memset(g_nds_tex_pltt, 0, sizeof(g_nds_tex_pltt));
    memset(g_nds_unmapped_sink, 0, sizeof(g_nds_unmapped_sink));

    /* Active-low DS keypad registers default to all buttons released (1-bits). */
    NDS_REG16(0x04000130U) = 0x03FFU; /* REG_KEYINPUT */
    NDS_REG16(0x027FFFA8U) = 0x007FU; /* HW_BUTTON_XY_BUF */
}
