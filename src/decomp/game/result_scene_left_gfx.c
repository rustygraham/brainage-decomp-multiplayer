#include "game/engine.h"
typedef unsigned char u8;
typedef unsigned short u16;
typedef unsigned int u32;
typedef signed int s32;

typedef struct {
    u8 pad0[0x6cc];
    s32 mode;
} Ctx_0206da28;

extern void FileLoader_ReadToBuffer(const char *input, void *destination, u32 count, s32 flags);
extern void FileLoader_ReadSlice(const char *input, s32 offset, void *destination, u32 count);

extern const char data_020cfe28[];
extern const char data_020cfe50[];
extern const char data_020cfe78[];
extern const char data_020cfe9c[];
extern const char data_020cfed0[];
extern const char data_020cff08[];
extern const char data_020cff40[];
extern const char data_020cff74[];
extern const char data_020cffa4[];
extern const char data_020cffd4[];
extern const char data_020d0000[];
extern const char data_020d0030[];
extern const char data_020d0060[];

void ResultScene_LoadLeftObjGfx(Ctx_0206da28 *ctx, u8 *dst) {
    const char *path;
    s32 val;
    s32 mode;
    u8 *p;

    FileLoader_ReadToBuffer(data_020cfe28, dst, 0x1c00, 0);
    FileLoader_ReadToBuffer(data_020cfe50, dst + 0x6400, 0x1c00, 0);
    FileLoader_ReadToBuffer(Locale_FormatAssetPath(data_020cfe78, -1), dst + 0x3400, 0x3000, 0);
    FileLoader_ReadSlice(data_020cfe9c, 0x1000, dst + 0x2c00, 0x800);

    p = dst + 0x1c00;
    path = 0;
    val = g_LastResultScore;
    mode = ctx->mode;

    if (mode == 0x2d) {
        if (val == 10) {
            path = Locale_FormatAssetPath(data_020cfed0, -1);
        } else if (val == 0) {
            path = Locale_FormatAssetPath(data_020cff08, -1);
        } else {
            path = Locale_FormatAssetPath(data_020cff40, -1);
        }
    } else if (mode == 0x2a) {
        if (val == 30) {
            path = Locale_FormatAssetPath(data_020cff74, -1);
        } else if (val == 0) {
            path = Locale_FormatAssetPath(data_020cffa4, -1);
        } else {
            path = Locale_FormatAssetPath(data_020cffd4, -1);
        }
    } else if (mode == 0x47 || mode == 0x48) {
        if (val == 5) {
            path = Locale_FormatAssetPath(data_020d0000, -1);
        } else if (val == 0) {
            path = Locale_FormatAssetPath(data_020d0030, -1);
        } else {
            path = Locale_FormatAssetPath(data_020d0060, -1);
        }
    }

    if (path != 0) {
        FileLoader_ReadToBuffer(path, p, 0x1800, 0);
    }
}
