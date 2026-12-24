#include "sdk/nitro.h"
#include "game/engine.h"
typedef unsigned char u8;
typedef signed char s8;
typedef unsigned short u16;
typedef short s16;
typedef unsigned int u32;
typedef int s32;

typedef void (*LoaderCb)(const void *, u32, u32);

extern const char data_020c9fa0[];
extern const char data_020c9fc4[];
extern const char data_020c9fe8[];
extern const char data_020ca00c[];
extern const char data_020ca030[];
extern const char data_020ca054[];
extern const char data_020ca078[];
extern const char data_020ca0a0[];

extern void Gfx_LoadMainBg2Scr(const void *src, u32 off, u32 size);
extern void Gfx_LoadMainBg0Scr(const void *src, u32 off, u32 size);

void RecordGraph_LoadSingleGfx(void *unused) {
    (void)unused;
    u16 *buf;
    s32 y, x;

    FileLoader_LoadWithCallback(data_020c9fa0, GX_LoadBG0Char, 0, 0, 0);
    FileLoader_LoadWithCallback(data_020c9fc4, Gfx_LoadMainBg0Scr, 0, 0, 0);
    FileLoader_LoadWithCallback(data_020c9fe8, GX_LoadBG2Char, 0, 0, 0);
    FileLoader_LoadWithCallback(data_020ca00c, Gfx_LoadMainBg2Scr, 0, 0, 0);
    FileLoader_LoadWithCallback(data_020ca030, GX_LoadBGPltt, 0, 0, 0);
    FileLoader_LoadWithCallback(data_020ca054, GX_LoadOBJ, 0, 0, 0);
    FileLoader_LoadWithCallback(Locale_FormatAssetPath(data_020ca078, -1), GX_LoadOBJ, 0, 0x6000, 0);
    FileLoader_LoadWithCallback(data_020ca0a0, GX_LoadOBJPltt, 0, 0, 0);
    buf = (u16 *)AppHeap_AllocArray(0x800);
    for (y = 0; y < 32; y++) {
        for (x = 0; x < 32; x++) {
            buf[y * 32 + x] = (u16)((y * 32 + x) | 0x4000);
        }
    }
    DC_FlushRange(buf, 0x800);
    Gfx_LoadMainBg1Scr(buf, 0, 0x800);
    AppHeap_FreeArray(buf);
}
