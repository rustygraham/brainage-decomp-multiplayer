#include "game/engine.h"
#include "sdk/nitro.h"
#include "game/save_system.h"
typedef unsigned char u8;
typedef unsigned short u16;
typedef unsigned int u32;
typedef int s32;

typedef struct {
    u8 pad0[0x6cc];
    s32 cur_slot_6cc;
    u8 pad6d0[8];
    s32 enabled_6d8[4];
} GalleryObj;


extern void Gfx_LoadMainBg0Scr(void *src, s32 dst, s32 sz);
extern void DrawingGallery_LoadSignatureThumbnail(GalleryObj *s, s32 slot, s32 screen, s32 idx, s32 small);
extern void DrawingGallery_LoadDrawingThumbnail(GalleryObj *s, s32 slot, s32 screen, s32 idx, s32 full);

void DrawingGallery_LayoutTwoPlayers(GalleryObj *s) {
    u16 *buf = (u16 *)AppHeap_AllocArray(0x800);
    s32 y, x, i;
    for (y = 0; y < 0x20; y++) {
        for (x = 0; x < 0x20; x++) {
            s32 idx = x + y * 0x20;
            buf[idx] = (u16)(idx | 0x6000);
        }
    }
    DC_FlushRange(buf, 0x800);
    Gfx_LoadMainBg0Scr(buf, 0, 0x800);
    Gfx_LoadSubBg0Scr(buf, 0, 0x800);
    AppHeap_FreeArray(buf);
    for (i = 0; i < 4; i++) {
        if (s->enabled_6d8[i] != 0) {
            if (i == s->cur_slot_6cc) {
                DrawingGallery_LoadDrawingThumbnail(s, i, 0, 0, 1);
            } else {
                DrawingGallery_LoadDrawingThumbnail(s, i, 1, 0, 1);
            }
        }
    }
    {
        s32 j;
        for (j = 0; j < 4; j++) {
            if (s->enabled_6d8[j] != 0 && g_ProfileSlotExists[j] != 0) {
                if (j == s->cur_slot_6cc) {
                    DrawingGallery_LoadSignatureThumbnail(s, j, 0, 0, 0);
                } else {
                    DrawingGallery_LoadSignatureThumbnail(s, j, 1, 0, 0);
                }
            }
        }
    }
}

void DrawingGallery_LayoutThreePlayers(GalleryObj *s) {
    s32 idx = 0;
    s32 i;
    for (i = 0; i < 4; i++) {
        if (s->enabled_6d8[i] != 0) {
            if (i == s->cur_slot_6cc) {
                DrawingGallery_LoadDrawingThumbnail(s, i, 0, 0, 0);
            } else {
                DrawingGallery_LoadDrawingThumbnail(s, i, 1, idx, 0);
                idx++;
            }
        }
    }
    {
        s32 k = 0;
        s32 j;
        for (j = 0; j < 4; j++) {
            if (s->enabled_6d8[j] != 0) {
                if (j == s->cur_slot_6cc) {
                    if (g_ProfileSlotExists[j] != 0) {
                        DrawingGallery_LoadSignatureThumbnail(s, j, 0, 0, 1);
                    }
                } else {
                    if (g_ProfileSlotExists[j] != 0) {
                        DrawingGallery_LoadSignatureThumbnail(s, j, 1, k, 1);
                    }
                    k++;
                }
            }
        }
    }
}

void DrawingGallery_LayoutFourPlayers(GalleryObj *s) {
    s32 idx = 0;
    s32 i;
    for (i = 0; i < 4; i++) {
        if (s->enabled_6d8[i] != 0) {
            if (i == s->cur_slot_6cc) {
                DrawingGallery_LoadDrawingThumbnail(s, i, 0, 0, 0);
            } else {
                if (idx == 0) {
                    DrawingGallery_LoadDrawingThumbnail(s, i, 0, 1, 0);
                } else if (idx == 1) {
                    DrawingGallery_LoadDrawingThumbnail(s, i, 1, 0, 0);
                } else if (idx == 2) {
                    DrawingGallery_LoadDrawingThumbnail(s, i, 1, 1, 0);
                }
                idx++;
            }
        }
    }
    {
        s32 k = 0;
        s32 j;
        for (j = 0; j < 4; j++) {
            if (s->enabled_6d8[j] != 0) {
                if (j == s->cur_slot_6cc) {
                    if (g_ProfileSlotExists[j] != 0) {
                        DrawingGallery_LoadSignatureThumbnail(s, j, 0, 0, 1);
                    }
                } else {
                    if (k == 0) {
                        if (g_ProfileSlotExists[j] != 0) {
                            DrawingGallery_LoadSignatureThumbnail(s, j, 0, 1, 1);
                        }
                    } else if (k == 1) {
                        if (g_ProfileSlotExists[j] != 0) {
                            DrawingGallery_LoadSignatureThumbnail(s, j, 1, 0, 1);
                        }
                    } else if (k == 2) {
                        if (g_ProfileSlotExists[j] != 0) {
                            DrawingGallery_LoadSignatureThumbnail(s, j, 1, 1, 1);
                        }
                    }
                    k++;
                }
            }
        }
    }
}
