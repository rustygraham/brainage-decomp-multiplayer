#ifndef BRAINAGE_WEB_UI_H
#define BRAINAGE_WEB_UI_H

#include <stdint.h>

/* Shared clean-room native DS UI & exact NFTR font measurement/rendering helpers
 * for Brain Age Multiplayer (V2-M3.5).
 *
 * Uses the user's loaded general_eu_14.NFTR directly via NitroSDK font lookup
 * primitives for exact pixel-width measurement, optical horizontal + vertical
 * centering, pixel-accurate truncation, and multi-color anti-aliased rendering
 * onto any 4bpp BG or OBJ canvas.
 */

#ifdef __cplusplus
extern "C" {
#endif

typedef void (*WebUiSetPxFn)(void *ctx, int px, int py, uint8_t colorIdx);

/* Measure exact rendered pixel width of a UTF-8/ASCII string using the loaded
 * general_eu_14.NFTR font from a TextMgr instance (or directly from a font ctx). */
int  WebUi_MeasureTextWidth(const void *textMgrPtr, const char *str);
int  WebUi_GetCapHeight(const void *textMgrPtr);

/* Render text via the user's loaded NFTR font directly to a 4bpp pixel setter
 * using an arbitrary 4-step anti-aliased color ramp:
 *   ramp[0] = faint AA edge, ramp[1] = light AA, ramp[2] = medium AA, ramp[3] = solid core. */
void WebUi_DrawText(const void *textMgrPtr, WebUiSetPxFn setPx, void *ctx,
                    int px_left, int py_cap_top, const char *str,
                    const uint8_t ramp[4]);

/* Render text centered both horizontally and vertically inside [bx..bx+bw, by..by+bh].
 * Single-character strings are optically centered using their actual inked pixel span. */
void WebUi_DrawTextCentered(const void *textMgrPtr, WebUiSetPxFn setPx, void *ctx,
                            int bx, int by, int bw, int bh, const char *str,
                            const uint8_t ramp[4]);

/* Render text left-aligned at px_left, vertically centered inside [by..by+bh],
 * truncating cleanly by exact NFTR pixel width (appending ".." if truncated)
 * so text never overflows maxW. */
void WebUi_DrawTextTruncated(const void *textMgrPtr, WebUiSetPxFn setPx, void *ctx,
                             int px_left, int by, int bh, int maxW, const char *str,
                             const uint8_t ramp[4]);

/* Standalone helpers to load general_eu_14.NFTR transiently and measure or blit
 * crisp anti-aliased text onto a 4bpp pixel setter (align: -1=left, 0=center, 1=right). */
void WebUi_BlitNftrTextTransient(const char *str, WebUiSetPxFn setPx, void *ctx,
                                 int bx, int by, int bw, int bh,
                                 const uint8_t ramp[4]);
int  WebUi_BlitNftrTextTransientAligned(const char *str, WebUiSetPxFn setPx, void *ctx,
                                        int bx, int by, int bw, int bh, int align,
                                        const uint8_t ramp[4]);

/* Cached shared general_eu_14.NFTR font helpers (loaded once outside AppHeap for
 * zero-allocation per-frame rendering in global DS overlays such as GameQueueUi). */
void WebUi_SharedFontReset(void);
int  WebUi_SharedFontEnsure(void);
int  WebUi_MeasureTextShared(const char *str);
int  WebUi_GetCapHeightShared(void);
void WebUi_DrawTextShared(WebUiSetPxFn setPx, void *ctx,
                          int px_left, int py_cap_top, const char *str,
                          const uint8_t ramp[4]);
void WebUi_DrawTextCenteredShared(WebUiSetPxFn setPx, void *ctx,
                                  int bx, int by, int bw, int bh, const char *str,
                                  const uint8_t ramp[4]);
void WebUi_DrawSingleGlyphOpticallyCenteredShared(WebUiSetPxFn setPx, void *ctx,
                                                  int bx, int by, int bw, int bh,
                                                  char ch, const uint8_t ramp[4]);
void WebUi_DrawTextTruncatedShared(WebUiSetPxFn setPx, void *ctx,
                                   int px_left, int by, int bh, int maxW, const char *str,
                                   const uint8_t ramp[4]);

#ifdef __cplusplus
}
#endif

#endif /* BRAINAGE_WEB_UI_H */
