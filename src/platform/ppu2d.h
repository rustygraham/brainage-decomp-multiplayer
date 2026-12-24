#ifndef BRAINAGE_WEB_PPU2D_H
#define BRAINAGE_WEB_PPU2D_H

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define NDS_SCREEN_WIDTH  256u
#define NDS_SCREEN_HEIGHT 192u
#define NDS_FB_BYTES      (NDS_SCREEN_WIDTH * NDS_SCREEN_HEIGHT * 4u)

extern uint8_t g_fb_main[NDS_FB_BYTES];
extern uint8_t g_fb_sub[NDS_FB_BYTES];

/* Render both Main (Engine A) and Sub (Engine B) 256x192 RGBA8888 framebuffers
 * from virtualized g_nds_io, g_nds_vram, g_nds_pal, and g_nds_oam. */
void ppu2d_render_frame(void);

#ifdef __cplusplus
}
#endif

#endif /* BRAINAGE_WEB_PPU2D_H */
