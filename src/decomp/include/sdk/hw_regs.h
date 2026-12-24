#ifndef BRAINAGE_SDK_HW_REGS_H
#define BRAINAGE_SDK_HW_REGS_H

/* Canonical Nintendo DS ARM9 MMIO register and memory-map macros.
 *
 * Uses portable_types.h (uptr) so pointer casts stay warning-free on both
 * 32-bit MWCCARM (matching ROM builds) and 64-bit Clang (--mode modern-check).
 *
 * Downstream ports may override NDS_REG32 / NDS_REG16 / NDS_REG8 and
 * NDS_MEM_* before including this header to redirect hardware register
 * and VRAM/Palette/OAM accesses without modifying game code.
 */

#include "portable_types.h"

/* Overridable hardware access primitives */
#ifndef NDS_REG32
#define NDS_REG32(addr) (*(volatile unsigned int *)(uptr)(addr))
#endif

#ifndef NDS_REG16
#define NDS_REG16(addr) (*(volatile unsigned short *)(uptr)(addr))
#endif

#ifndef NDS_REG8
#define NDS_REG8(addr) (*(volatile unsigned char *)(uptr)(addr))
#endif

#ifndef NDS_MEM_PTR
#define NDS_MEM_PTR(addr) ((void *)(uptr)(addr))
#endif

#ifndef NDS_MEM_U8
#define NDS_MEM_U8(addr) ((unsigned char *)(uptr)(addr))
#endif

#ifndef NDS_MEM_U16
#define NDS_MEM_U16(addr) ((unsigned short *)(uptr)(addr))
#endif

#ifndef NDS_MEM_U32
#define NDS_MEM_U32(addr) ((unsigned int *)(uptr)(addr))
#endif

#ifndef NDS_MEM_VU16
#define NDS_MEM_VU16(addr) ((volatile unsigned short *)(uptr)(addr))
#endif

#ifndef NDS_MEM_VU32
#define NDS_MEM_VU32(addr) ((volatile unsigned int *)(uptr)(addr))
#endif

/* =========================================================================
 * Physical Hardware Base Addresses
 * ========================================================================= */

#define HW_REG_BASE                 0x04000000U

/* DTCM (Data Tightly Coupled Memory) */
#define HW_DTCM_ADDR                0x027E0000U
#define HW_INTR_CHECK_BUF_ADDR      0x027E3FF8U
#define HW_DTCM                     NDS_MEM_PTR(HW_DTCM_ADDR)
#define HW_DTCM_VU32                NDS_MEM_VU32(HW_DTCM_ADDR)

/* Shared Main RAM System Buffers */
#define HW_VBLANK_COUNT_BUF_ADDR    0x027FFC3CU
#define HW_BUTTON_XY_BUF_ADDR       0x027FFFA8U
#define HW_VBLANK_COUNT_BUF         NDS_REG32(HW_VBLANK_COUNT_BUF_ADDR)
#define HW_BUTTON_XY_BUF            NDS_REG16(HW_BUTTON_XY_BUF_ADDR)

/* Palette RAM (Main & Sub Engines) */
#define HW_BG_PLTT_ADDR             0x05000000U
#define HW_OBJ_PLTT_ADDR            0x05000200U
#define HW_DB_BG_PLTT_ADDR          0x05000400U
#define HW_DB_OBJ_PLTT_ADDR         0x05000600U

#define HW_BG_PLTT                  NDS_MEM_PTR(HW_BG_PLTT_ADDR)
#define HW_OBJ_PLTT                 NDS_MEM_PTR(HW_OBJ_PLTT_ADDR)
#define HW_DB_BG_PLTT               NDS_MEM_PTR(HW_DB_BG_PLTT_ADDR)
#define HW_DB_OBJ_PLTT              NDS_MEM_PTR(HW_DB_OBJ_PLTT_ADDR)

#define HW_BG_PLTT_U16              NDS_MEM_U16(HW_BG_PLTT_ADDR)
#define HW_OBJ_PLTT_U16             NDS_MEM_U16(HW_OBJ_PLTT_ADDR)
#define HW_DB_BG_PLTT_U16           NDS_MEM_U16(HW_DB_BG_PLTT_ADDR)
#define HW_DB_OBJ_PLTT_U16          NDS_MEM_U16(HW_DB_OBJ_PLTT_ADDR)

#define HW_BG_PLTT_VU16             NDS_MEM_VU16(HW_BG_PLTT_ADDR)
#define HW_OBJ_PLTT_VU16            NDS_MEM_VU16(HW_OBJ_PLTT_ADDR)
#define HW_DB_BG_PLTT_VU16          NDS_MEM_VU16(HW_DB_BG_PLTT_ADDR)
#define HW_DB_OBJ_PLTT_VU16         NDS_MEM_VU16(HW_DB_OBJ_PLTT_ADDR)

/* VRAM (Main, Sub, & LCDC) */
#define HW_BG_VRAM_ADDR             0x06000000U
#define HW_DB_BG_VRAM_ADDR          0x06200000U
#define HW_OBJ_VRAM_ADDR            0x06400000U
#define HW_DB_OBJ_VRAM_ADDR         0x06600000U
#define HW_LCDC_VRAM_ADDR           0x06800000U

#define HW_BG_VRAM                  NDS_MEM_PTR(HW_BG_VRAM_ADDR)
#define HW_DB_BG_VRAM               NDS_MEM_PTR(HW_DB_BG_VRAM_ADDR)
#define HW_OBJ_VRAM                 NDS_MEM_PTR(HW_OBJ_VRAM_ADDR)
#define HW_DB_OBJ_VRAM              NDS_MEM_PTR(HW_DB_OBJ_VRAM_ADDR)
#define HW_LCDC_VRAM                NDS_MEM_PTR(HW_LCDC_VRAM_ADDR)

#define HW_BG_VRAM_U8               NDS_MEM_U8(HW_BG_VRAM_ADDR)
#define HW_DB_BG_VRAM_U8            NDS_MEM_U8(HW_DB_BG_VRAM_ADDR)
#define HW_OBJ_VRAM_U8              NDS_MEM_U8(HW_OBJ_VRAM_ADDR)
#define HW_DB_OBJ_VRAM_U8           NDS_MEM_U8(HW_DB_OBJ_VRAM_ADDR)
#define HW_LCDC_VRAM_U8             NDS_MEM_U8(HW_LCDC_VRAM_ADDR)

/* OAM (Main & Sub Engines) */
#define HW_OAM_ADDR                 0x07000000U
#define HW_DB_OAM_ADDR              0x07000400U
#define HW_OAM                      NDS_MEM_PTR(HW_OAM_ADDR)
#define HW_DB_OAM                   NDS_MEM_PTR(HW_DB_OAM_ADDR)

/* =========================================================================
 * Main Engine 2D / 3D Display I/O Registers (0x04000000 - 0x0400006F)
 * ========================================================================= */

#define REG_DISPCNT_ADDR            0x04000000U
#define REG_DISPSTAT_ADDR           0x04000004U
#define REG_VCOUNT_ADDR             0x04000006U

#define REG_BG0CNT_ADDR             0x04000008U
#define REG_BG1CNT_ADDR             0x0400000AU
#define REG_BG2CNT_ADDR             0x0400000CU
#define REG_BG3CNT_ADDR             0x0400000EU

#define REG_BG0HOFS_ADDR            0x04000010U
#define REG_BG0VOFS_ADDR            0x04000012U
#define REG_BG1HOFS_ADDR            0x04000014U
#define REG_BG1VOFS_ADDR            0x04000016U
#define REG_BG2HOFS_ADDR            0x04000018U
#define REG_BG2VOFS_ADDR            0x0400001AU
#define REG_BG3HOFS_ADDR            0x0400001CU
#define REG_BG3VOFS_ADDR            0x0400001EU

#define REG_BG2PA_ADDR              0x04000020U
#define REG_BG2PB_ADDR              0x04000022U
#define REG_BG2PC_ADDR              0x04000024U
#define REG_BG2PD_ADDR              0x04000026U
#define REG_BG2X_ADDR               0x04000028U
#define REG_BG2Y_ADDR               0x0400002CU

#define REG_BG3PA_ADDR              0x04000030U
#define REG_BG3PB_ADDR              0x04000032U
#define REG_BG3PC_ADDR              0x04000034U
#define REG_BG3PD_ADDR              0x04000036U
#define REG_BG3X_ADDR               0x04000038U
#define REG_BG3Y_ADDR               0x0400003CU

#define REG_WIN0H_ADDR              0x04000040U
#define REG_WIN1H_ADDR              0x04000042U
#define REG_WIN0V_ADDR              0x04000044U
#define REG_WIN1V_ADDR              0x04000046U
#define REG_WININ_ADDR              0x04000048U
#define REG_WINOUT_ADDR             0x0400004AU
#define REG_MOSAIC_ADDR             0x0400004CU

#define REG_BLDCNT_ADDR             0x04000050U
#define REG_BLDALPHA_ADDR           0x04000052U
#define REG_BLDY_ADDR               0x04000054U

#define REG_DISP3DCNT_ADDR          0x04000060U
#define REG_DISPCAPCNT_ADDR         0x04000064U
#define REG_MASTER_BRIGHT_ADDR      0x0400006CU

#define REG_DISPCNT                 NDS_REG32(REG_DISPCNT_ADDR)
#define REG_DISPSTAT                NDS_REG16(REG_DISPSTAT_ADDR)
#define REG_VCOUNT                  NDS_REG16(REG_VCOUNT_ADDR)

#define REG_BG0CNT                  NDS_REG16(REG_BG0CNT_ADDR)
#define REG_BG1CNT                  NDS_REG16(REG_BG1CNT_ADDR)
#define REG_BG2CNT                  NDS_REG16(REG_BG2CNT_ADDR)
#define REG_BG3CNT                  NDS_REG16(REG_BG3CNT_ADDR)

#define REG_BG0OFS                  NDS_REG32(REG_BG0HOFS_ADDR)
#define REG_BG1OFS                  NDS_REG32(REG_BG1HOFS_ADDR)
#define REG_BG2OFS                  NDS_REG32(REG_BG2HOFS_ADDR)
#define REG_BG3OFS                  NDS_REG32(REG_BG3HOFS_ADDR)

#define REG_BG0HOFS                 NDS_REG16(REG_BG0HOFS_ADDR)
#define REG_BG0VOFS                 NDS_REG16(REG_BG0VOFS_ADDR)
#define REG_BG1HOFS                 NDS_REG16(REG_BG1HOFS_ADDR)
#define REG_BG1VOFS                 NDS_REG16(REG_BG1VOFS_ADDR)
#define REG_BG2HOFS                 NDS_REG16(REG_BG2HOFS_ADDR)
#define REG_BG2VOFS                 NDS_REG16(REG_BG2VOFS_ADDR)
#define REG_BG3HOFS                 NDS_REG16(REG_BG3HOFS_ADDR)
#define REG_BG3VOFS                 NDS_REG16(REG_BG3VOFS_ADDR)

#define REG_BG2PA                   NDS_REG16(REG_BG2PA_ADDR)
#define REG_BG2PB                   NDS_REG16(REG_BG2PB_ADDR)
#define REG_BG2PC                   NDS_REG16(REG_BG2PC_ADDR)
#define REG_BG2PD                   NDS_REG16(REG_BG2PD_ADDR)
#define REG_BG2X                    NDS_REG32(REG_BG2X_ADDR)
#define REG_BG2Y                    NDS_REG32(REG_BG2Y_ADDR)

#define REG_BG3PA                   NDS_REG16(REG_BG3PA_ADDR)
#define REG_BG3PB                   NDS_REG16(REG_BG3PB_ADDR)
#define REG_BG3PC                   NDS_REG16(REG_BG3PC_ADDR)
#define REG_BG3PD                   NDS_REG16(REG_BG3PD_ADDR)
#define REG_BG3X                    NDS_REG32(REG_BG3X_ADDR)
#define REG_BG3Y                    NDS_REG32(REG_BG3Y_ADDR)

#define REG_WIN0H                   NDS_REG16(REG_WIN0H_ADDR)
#define REG_WIN1H                   NDS_REG16(REG_WIN1H_ADDR)
#define REG_WIN0V                   NDS_REG16(REG_WIN0V_ADDR)
#define REG_WIN1V                   NDS_REG16(REG_WIN1V_ADDR)
#define REG_WININ                   NDS_REG16(REG_WININ_ADDR)
#define REG_WINOUT                  NDS_REG16(REG_WINOUT_ADDR)
#define REG_MOSAIC                  NDS_REG16(REG_MOSAIC_ADDR)

#define REG_BLDCNT                  NDS_REG16(REG_BLDCNT_ADDR)
#define REG_BLDALPHA                NDS_REG16(REG_BLDALPHA_ADDR)
#define REG_BLDY                    NDS_REG16(REG_BLDY_ADDR)

#define REG_DISP3DCNT               NDS_REG16(REG_DISP3DCNT_ADDR)
#define REG_DISPCAPCNT              NDS_REG32(REG_DISPCAPCNT_ADDR)
#define REG_MASTER_BRIGHT           NDS_REG16(REG_MASTER_BRIGHT_ADDR)

/* =========================================================================
 * DMA, Keypad, Interrupts, VRAM Control, Power, & 3D Geometry Engine
 * ========================================================================= */

#define REG_DMA0SAD_ADDR            0x040000B0U
#define REG_DMA0DAD_ADDR            0x040000B4U
#define REG_DMA0CNT_ADDR            0x040000B8U
#define REG_DMA1SAD_ADDR            0x040000BCU
#define REG_DMA1DAD_ADDR            0x040000C0U
#define REG_DMA1CNT_ADDR            0x040000C4U
#define REG_DMA2SAD_ADDR            0x040000C8U
#define REG_DMA2DAD_ADDR            0x040000CCU
#define REG_DMA2CNT_ADDR            0x040000D0U
#define REG_DMA3SAD_ADDR            0x040000D4U
#define REG_DMA3DAD_ADDR            0x040000D8U
#define REG_DMA3CNT_ADDR            0x040000DCU

#define REG_DMA0SAD                 NDS_REG32(REG_DMA0SAD_ADDR)
#define REG_DMA0DAD                 NDS_REG32(REG_DMA0DAD_ADDR)
#define REG_DMA0CNT                 NDS_REG32(REG_DMA0CNT_ADDR)
#define REG_DMA1SAD                 NDS_REG32(REG_DMA1SAD_ADDR)
#define REG_DMA1DAD                 NDS_REG32(REG_DMA1DAD_ADDR)
#define REG_DMA1CNT                 NDS_REG32(REG_DMA1CNT_ADDR)
#define REG_DMA2SAD                 NDS_REG32(REG_DMA2SAD_ADDR)
#define REG_DMA2DAD                 NDS_REG32(REG_DMA2DAD_ADDR)
#define REG_DMA2CNT                 NDS_REG32(REG_DMA2CNT_ADDR)
#define REG_DMA3SAD                 NDS_REG32(REG_DMA3SAD_ADDR)
#define REG_DMA3DAD                 NDS_REG32(REG_DMA3DAD_ADDR)
#define REG_DMA3CNT                 NDS_REG32(REG_DMA3CNT_ADDR)

#define REG_KEYINPUT_ADDR           0x04000130U
#define REG_KEYCNT_ADDR             0x04000132U
#define REG_KEYINPUT                NDS_REG16(REG_KEYINPUT_ADDR)
#define REG_KEYCNT                  NDS_REG16(REG_KEYCNT_ADDR)

#define REG_IME_ADDR                0x04000208U
#define REG_IE_ADDR                 0x04000210U
#define REG_IF_ADDR                 0x04000214U
#define REG_IME                     NDS_REG16(REG_IME_ADDR)
#define REG_IE                      NDS_REG32(REG_IE_ADDR)
#define REG_IF                      NDS_REG32(REG_IF_ADDR)

#define REG_VRAMCNT_A_ADDR          0x04000240U
#define REG_VRAMCNT_B_ADDR          0x04000241U
#define REG_VRAMCNT_C_ADDR          0x04000242U
#define REG_VRAMCNT_D_ADDR          0x04000243U
#define REG_VRAMCNT_E_ADDR          0x04000244U
#define REG_VRAMCNT_F_ADDR          0x04000245U
#define REG_VRAMCNT_G_ADDR          0x04000246U
#define REG_VRAMCNT_WRAM_ADDR       0x04000247U
#define REG_VRAMCNT_H_ADDR          0x04000248U
#define REG_VRAMCNT_I_ADDR          0x04000249U

#define REG_VRAMCNT_A               NDS_REG8(REG_VRAMCNT_A_ADDR)
#define REG_VRAMCNT_B               NDS_REG8(REG_VRAMCNT_B_ADDR)
#define REG_VRAMCNT_C               NDS_REG8(REG_VRAMCNT_C_ADDR)
#define REG_VRAMCNT_D               NDS_REG8(REG_VRAMCNT_D_ADDR)
#define REG_VRAMCNT_E               NDS_REG8(REG_VRAMCNT_E_ADDR)
#define REG_VRAMCNT_F               NDS_REG8(REG_VRAMCNT_F_ADDR)
#define REG_VRAMCNT_G               NDS_REG8(REG_VRAMCNT_G_ADDR)
#define REG_VRAMCNT_WRAM            NDS_REG8(REG_VRAMCNT_WRAM_ADDR)
#define REG_VRAMCNT_H               NDS_REG8(REG_VRAMCNT_H_ADDR)
#define REG_VRAMCNT_I               NDS_REG8(REG_VRAMCNT_I_ADDR)

#define REG_POWCNT1_ADDR            0x04000304U
#define REG_POWCNT1                 NDS_REG16(REG_POWCNT1_ADDR)

#define REG_SWAP_BUFFERS_ADDR       0x04000540U
#define REG_SWAP_BUFFERS            NDS_REG32(REG_SWAP_BUFFERS_ADDR)

/* =========================================================================
 * Sub Engine 2D Display I/O Registers (0x04001000 - 0x0400106F)
 * ========================================================================= */

#define REG_DISPCNT_SUB_ADDR        0x04001000U

#define REG_BG0CNT_SUB_ADDR         0x04001008U
#define REG_BG1CNT_SUB_ADDR         0x0400100AU
#define REG_BG2CNT_SUB_ADDR         0x0400100CU
#define REG_BG3CNT_SUB_ADDR         0x0400100EU

#define REG_BG0HOFS_SUB_ADDR        0x04001010U
#define REG_BG0VOFS_SUB_ADDR        0x04001012U
#define REG_BG1HOFS_SUB_ADDR        0x04001014U
#define REG_BG1VOFS_SUB_ADDR        0x04001016U
#define REG_BG2HOFS_SUB_ADDR        0x04001018U
#define REG_BG2VOFS_SUB_ADDR        0x0400101AU
#define REG_BG3HOFS_SUB_ADDR        0x0400101CU
#define REG_BG3VOFS_SUB_ADDR        0x0400101EU

#define REG_BG2PA_SUB_ADDR          0x04001020U
#define REG_BG2PB_SUB_ADDR          0x04001022U
#define REG_BG2PC_SUB_ADDR          0x04001024U
#define REG_BG2PD_SUB_ADDR          0x04001026U
#define REG_BG2X_SUB_ADDR           0x04001028U
#define REG_BG2Y_SUB_ADDR           0x0400102CU

#define REG_BG3PA_SUB_ADDR          0x04001030U
#define REG_BG3PB_SUB_ADDR          0x04001032U
#define REG_BG3PC_SUB_ADDR          0x04001034U
#define REG_BG3PD_SUB_ADDR          0x04001036U
#define REG_BG3X_SUB_ADDR           0x04001038U
#define REG_BG3Y_SUB_ADDR           0x0400103CU

#define REG_WIN0H_SUB_ADDR          0x04001040U
#define REG_WIN1H_SUB_ADDR          0x04001042U
#define REG_WIN0V_SUB_ADDR          0x04001044U
#define REG_WIN1V_SUB_ADDR          0x04001046U
#define REG_WININ_SUB_ADDR          0x04001048U
#define REG_WINOUT_SUB_ADDR         0x0400104AU
#define REG_MOSAIC_SUB_ADDR         0x0400104CU

#define REG_BLDCNT_SUB_ADDR         0x04001050U
#define REG_BLDALPHA_SUB_ADDR       0x04001052U
#define REG_BLDY_SUB_ADDR           0x04001054U

#define REG_MASTER_BRIGHT_SUB_ADDR  0x0400106CU

#define REG_DISPCNT_SUB             NDS_REG32(REG_DISPCNT_SUB_ADDR)

#define REG_BG0CNT_SUB              NDS_REG16(REG_BG0CNT_SUB_ADDR)
#define REG_BG1CNT_SUB              NDS_REG16(REG_BG1CNT_SUB_ADDR)
#define REG_BG2CNT_SUB              NDS_REG16(REG_BG2CNT_SUB_ADDR)
#define REG_BG3CNT_SUB              NDS_REG16(REG_BG3CNT_SUB_ADDR)

#define REG_BG0OFS_SUB              NDS_REG32(REG_BG0HOFS_SUB_ADDR)
#define REG_BG1OFS_SUB              NDS_REG32(REG_BG1HOFS_SUB_ADDR)
#define REG_BG2OFS_SUB              NDS_REG32(REG_BG2HOFS_SUB_ADDR)
#define REG_BG3OFS_SUB              NDS_REG32(REG_BG3HOFS_SUB_ADDR)

#define REG_BG0HOFS_SUB             NDS_REG16(REG_BG0HOFS_SUB_ADDR)
#define REG_BG0VOFS_SUB             NDS_REG16(REG_BG0VOFS_SUB_ADDR)
#define REG_BG1HOFS_SUB             NDS_REG16(REG_BG1HOFS_SUB_ADDR)
#define REG_BG1VOFS_SUB             NDS_REG16(REG_BG1VOFS_SUB_ADDR)
#define REG_BG2HOFS_SUB             NDS_REG16(REG_BG2HOFS_SUB_ADDR)
#define REG_BG2VOFS_SUB             NDS_REG16(REG_BG2VOFS_SUB_ADDR)
#define REG_BG3HOFS_SUB             NDS_REG16(REG_BG3HOFS_SUB_ADDR)
#define REG_BG3VOFS_SUB             NDS_REG16(REG_BG3VOFS_SUB_ADDR)

#define REG_BG2PA_SUB               NDS_REG16(REG_BG2PA_SUB_ADDR)
#define REG_BG2PB_SUB               NDS_REG16(REG_BG2PB_SUB_ADDR)
#define REG_BG2PC_SUB               NDS_REG16(REG_BG2PC_SUB_ADDR)
#define REG_BG2PD_SUB               NDS_REG16(REG_BG2PD_SUB_ADDR)
#define REG_BG2X_SUB                NDS_REG32(REG_BG2X_SUB_ADDR)
#define REG_BG2Y_SUB                NDS_REG32(REG_BG2Y_SUB_ADDR)

#define REG_BG3PA_SUB               NDS_REG16(REG_BG3PA_SUB_ADDR)
#define REG_BG3PB_SUB               NDS_REG16(REG_BG3PB_SUB_ADDR)
#define REG_BG3PC_SUB               NDS_REG16(REG_BG3PC_SUB_ADDR)
#define REG_BG3PD_SUB               NDS_REG16(REG_BG3PD_SUB_ADDR)
#define REG_BG3X_SUB                NDS_REG32(REG_BG3X_SUB_ADDR)
#define REG_BG3Y_SUB                NDS_REG32(REG_BG3Y_SUB_ADDR)

#define REG_WIN0H_SUB               NDS_REG16(REG_WIN0H_SUB_ADDR)
#define REG_WIN1H_SUB               NDS_REG16(REG_WIN1H_SUB_ADDR)
#define REG_WIN0V_SUB               NDS_REG16(REG_WIN0V_SUB_ADDR)
#define REG_WIN1V_SUB               NDS_REG16(REG_WIN1V_SUB_ADDR)
#define REG_WININ_SUB               NDS_REG16(REG_WININ_SUB_ADDR)
#define REG_WINOUT_SUB              NDS_REG16(REG_WINOUT_SUB_ADDR)
#define REG_MOSAIC_SUB              NDS_REG16(REG_MOSAIC_SUB_ADDR)

#define REG_BLDCNT_SUB              NDS_REG16(REG_BLDCNT_SUB_ADDR)
#define REG_BLDALPHA_SUB            NDS_REG16(REG_BLDALPHA_SUB_ADDR)
#define REG_BLDY_SUB                NDS_REG16(REG_BLDY_SUB_ADDR)

#define REG_MASTER_BRIGHT_SUB       NDS_REG16(REG_MASTER_BRIGHT_SUB_ADDR)

#endif /* BRAINAGE_SDK_HW_REGS_H */
