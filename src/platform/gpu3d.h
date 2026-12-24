#ifndef BRAINAGE_WEB_GPU3D_H
#define BRAINAGE_WEB_GPU3D_H

/* Software Nintendo DS 3D Geometry Engine & Scanline Rasterizer (256x192 RGBA8888).
 *
 * Implements:
 * - Projection (1), Position (31), Vector/Direction (31), and Texture (1) matrix stacks
 *   in DS row-vector convention (v_out = v * M_pos * M_proj, M_cur = M_op * M_cur).
 * - Packed DS 4-command-per-word display-list execution (gpu3d_exec_dl) & direct commands:
 *   MTX_*, BEGIN_VTXS (TRIANGLES, QUADS, TRIANGLE_STRIP, QUAD_STRIP), END_VTXS,
 *   VTX_16, VTX_10, VTX_XY, VTX_XZ, VTX_YZ, VTX_DIFF, COLOR, NORMAL, TEXCOORD,
 *   POLYGON_ATTR, TEXIMAGE_PARAM, PLTT_BASE, DIF_AMB, SPE_EMI, LIGHT_VECTOR,
 *   LIGHT_COLOR, SHININESS, VIEWPORT, SWAP_BUFFERS.
 * - DS directional lighting (4 lights: ambient + diffuse + specular + 128-entry shininess LUT).
 * - DS texture sampling (4-color, 16-color, 256-color, A3I5, A5I3, Direct, 4x4 compressed).
 * - Near-plane clip (z + w >= 0), DS front/back-face culling, perspective-correct
 *   UV/Gouraud rasterization with 24-bit depth buffer, and transparent clear color.
 */

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define GPU3D_WIDTH   256
#define GPU3D_HEIGHT  192
#define GPU3D_FB_SIZE (GPU3D_WIDTH * GPU3D_HEIGHT * 4)

void gpu3d_init(void);
void gpu3d_reset(void);
void gpu3d_reset_mtx_stack(void);

/* Clear color & horizontal offset (G3X_SetClearColor / G3X_SetHOffset) */
void gpu3d_set_clear_color(uint16_t rgb555, uint8_t alpha5, uint16_t depth15, uint8_t poly_id, int fog);
void gpu3d_set_hoffset(int32_t offset);
int32_t gpu3d_get_hoffset(void);
void gpu3d_set_shininess(const uint32_t *table32);

/* Execute a single DS GX command + parameter words, or a packed DS display list */
void gpu3d_exec_cmd(uint8_t cmd, const uint32_t *params, uint32_t param_count);
void gpu3d_exec_dl(const uint32_t *dl, uint32_t byte_len);

/* Swap back buffer -> front buffer (called on SWAP_BUFFERS or end of frame) */
void gpu3d_swap_buffers(void);
void gpu3d_commit_frame(void);

/* Front-buffer readback for Main BG0 3D compositing in ppu2d.c */
const uint8_t *gpu3d_get_fb_rgba(void);
uint32_t gpu3d_get_last_tri_count(void);

#ifdef __cplusplus
}
#endif

#endif /* BRAINAGE_WEB_GPU3D_H */
