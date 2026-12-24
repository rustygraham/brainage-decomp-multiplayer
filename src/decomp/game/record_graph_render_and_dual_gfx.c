#include "game/ui_framework.h"
#include "sdk/nitro.h"
typedef unsigned char u8;
typedef signed char s8;
typedef unsigned short u16;
typedef signed short s16;
typedef unsigned int u32;
typedef signed int s32;

typedef struct {
    u8 pad0[0x258];
    s32 f258;
    s32 f25c;
    u8 pad260[0x24];
    s32 f284;
    u8 pad288[0x43c];
    s32 f6c4;
    u8 pad6c8[0x18];
    s32 f6e0;
    s32 f6e4;
    s32 f6e8;
    s32 f6ec;
    u8 pad6f0[0x80];
    u8 f770[2];
    u8 f772[2];
    s32 f774[62];
    u8 pad86c[8];
    s32 f874;
} Obj3751C;

extern const s8 data_020c9b10[];
extern const s8 data_020c9b34[];
extern const s8 data_020c9b58[];
extern const s8 data_020c9b7c[];
extern const s8 data_020c9ba0[];
extern const s8 data_020c9bc4[];
extern const s8 data_020c9be8[];
extern const s8 data_020c9c10[];
extern const s8 data_020c9c34[];
extern const s8 data_020c9c58[];
extern const s8 data_020c9c7c[];
extern const s8 data_020c9ca0[];
extern const s8 data_020c9cc4[];
extern const s8 data_020c9ce8[];
extern const s8 data_020c9d0c[];
extern const s8 data_020c9d34[];
extern const s8 data_020c9d58[];
extern const s8 data_020c9d7c[];
extern const s8 data_020c9da0[];
extern const s8 data_020c9dc4[];
extern const s8 data_020c9de8[];
extern const s8 data_020c9e0c[];
extern const s8 data_020c9e30[];
extern const s8 data_020c9e58[];
extern const s8 data_020c9e7c[];
extern const s8 data_020c9ea0[];
extern const s8 data_020c9ec4[];
extern const s8 data_020c9ee8[];
extern const s8 data_020c9f0c[];
extern const s8 data_020c9f30[];
extern const s8 data_020c9f54[];
extern const s8 data_020c9f7c[];

extern void FileLoader_LoadWithCallback(const void *input, void *callback, u32 offset, void *argument, u32 count);
extern const void *Locale_FormatAssetPath(const void *format, s32 arg);
extern void *AppHeap_AllocArray(u32 sz);
extern void Gfx_LoadMainBg1Scr(const void *src, u32 off, u32 size);
extern void Gfx_LoadSubBg1Scr(const void *src, u32 off, u32 size);
extern void AppHeap_FreeArray(void *p);
extern void Gfx_LoadMainBg0Scr(const void *src, u32 off, u32 size);
extern void Gfx_LoadMainBg2Scr(const void *src, u32 off, u32 size);
extern void Gfx_LoadSubBg0Scr(const void *src, u32 off, u32 size);
extern void Gfx_LoadSubBg2Scr(const void *src, u32 off, u32 size);

void RecordGraph_LoadDualGfxRightHanded(void *unused) {
    (void)unused;
    u16 *buf;
    s32 y, x;

    FileLoader_LoadWithCallback(data_020c9d58, GX_LoadBG0Char, 0, (void *)0, 0);
    FileLoader_LoadWithCallback(data_020c9d7c, Gfx_LoadMainBg0Scr, 0, (void *)0, 0);
    FileLoader_LoadWithCallback(data_020c9da0, GX_LoadBG2Char, 0, (void *)0, 0);
    FileLoader_LoadWithCallback(data_020c9dc4, Gfx_LoadMainBg2Scr, 0, (void *)0, 0);
    FileLoader_LoadWithCallback(data_020c9de8, GX_LoadBGPltt, 0, (void *)0, 0);
    FileLoader_LoadWithCallback(data_020c9e0c, GX_LoadOBJ, 0, (void *)0, 0);
    FileLoader_LoadWithCallback(Locale_FormatAssetPath(data_020c9e30, -1), GX_LoadOBJ, 0, (void *)0x6000, 0);
    FileLoader_LoadWithCallback(data_020c9e58, GX_LoadOBJPltt, 0, (void *)0, 0);
    FileLoader_LoadWithCallback(data_020c9e7c, GXS_LoadBG0Char, 0, (void *)0, 0);
    FileLoader_LoadWithCallback(data_020c9ea0, Gfx_LoadSubBg0Scr, 0, (void *)0, 0);
    FileLoader_LoadWithCallback(data_020c9ec4, GXS_LoadBG2Char, 0, (void *)0, 0);
    FileLoader_LoadWithCallback(data_020c9ee8, Gfx_LoadSubBg2Scr, 0, (void *)0, 0);
    FileLoader_LoadWithCallback(data_020c9f0c, GXS_LoadBGPltt, 0, (void *)0, 0);
    FileLoader_LoadWithCallback(data_020c9f30, GXS_LoadOBJ, 0, (void *)0, 0);
    FileLoader_LoadWithCallback(Locale_FormatAssetPath(data_020c9f54, -1), GXS_LoadOBJ, 0, (void *)0x6000, 0);
    FileLoader_LoadWithCallback(data_020c9f7c, GXS_LoadOBJPltt, 0, (void *)0, 0);

    buf = (u16 *)AppHeap_AllocArray(0x800);
    for (y = 0; y < 32; y++) {
        for (x = 0; x < 32; x++) {
            buf[y * 32 + x] = (u16)((y * 32 + x) | 0x4000);
        }
    }
    DC_FlushRange(buf, 0x800);
    Gfx_LoadMainBg1Scr(buf, 0, 0x800);
    Gfx_LoadSubBg1Scr(buf, 0, 0x800);
    AppHeap_FreeArray(buf);
}

void RecordGraph_LoadDualGfxLeftHanded(void *unused) {
    (void)unused;
    u16 *buf;
    s32 y, x;

    FileLoader_LoadWithCallback(data_020c9b10, GX_LoadBG0Char, 0, (void *)0, 0);
    FileLoader_LoadWithCallback(data_020c9b34, Gfx_LoadMainBg0Scr, 0, (void *)0, 0);
    FileLoader_LoadWithCallback(data_020c9b58, GX_LoadBG2Char, 0, (void *)0, 0);
    FileLoader_LoadWithCallback(data_020c9b7c, Gfx_LoadMainBg2Scr, 0, (void *)0, 0);
    FileLoader_LoadWithCallback(data_020c9ba0, GX_LoadBGPltt, 0, (void *)0, 0);
    FileLoader_LoadWithCallback(data_020c9bc4, GX_LoadOBJ, 0, (void *)0, 0);
    FileLoader_LoadWithCallback(Locale_FormatAssetPath(data_020c9be8, -1), GX_LoadOBJ, 0, (void *)0x6000, 0);
    FileLoader_LoadWithCallback(data_020c9c10, GX_LoadOBJPltt, 0, (void *)0, 0);
    FileLoader_LoadWithCallback(data_020c9c34, GXS_LoadBG0Char, 0, (void *)0, 0);
    FileLoader_LoadWithCallback(data_020c9c58, Gfx_LoadSubBg0Scr, 0, (void *)0, 0);
    FileLoader_LoadWithCallback(data_020c9c7c, GXS_LoadBG2Char, 0, (void *)0, 0);
    FileLoader_LoadWithCallback(data_020c9ca0, Gfx_LoadSubBg2Scr, 0, (void *)0, 0);
    FileLoader_LoadWithCallback(data_020c9cc4, GXS_LoadBGPltt, 0, (void *)0, 0);
    FileLoader_LoadWithCallback(data_020c9ce8, GXS_LoadOBJ, 0, (void *)0, 0);
    FileLoader_LoadWithCallback(Locale_FormatAssetPath(data_020c9d0c, -1), GXS_LoadOBJ, 0, (void *)0x6000, 0);
    FileLoader_LoadWithCallback(data_020c9d34, GXS_LoadOBJPltt, 0, (void *)0, 0);

    buf = (u16 *)AppHeap_AllocArray(0x800);
    for (y = 0; y < 32; y++) {
        for (x = 0; x < 32; x++) {
            buf[y * 32 + x] = (u16)((y * 32 + x) | 0x4000);
        }
    }
    DC_FlushRange(buf, 0x800);
    Gfx_LoadMainBg1Scr(buf, 0, 0x800);
    Gfx_LoadSubBg1Scr(buf, 0, 0x800);
    AppHeap_FreeArray(buf);
}

void RecordGraph_RenderSprites(Obj3751C *s) {
    s32 panel0;
    s32 panel1;
    s32 i;
    s32 x;
    s32 y;
    s32 y2;

    if (s->f6e0 < 3) {
        panel1 = 1;
        panel0 = 0;
    } else {
        panel1 = 0;
        panel0 = 1;
    }

    if (s->f6ec == 0) {
        {
            s32 i;
            for (i = 0; i < 31; i++) {
                if (s->f774[i] != 0) {
                    SpriteGroup_SelectSprite(s, panel0, 0, 0x23);
                    s->f258 = (s->f774[i] + 1) << 12;
                    s->f25c = (i * 5 + 0x21) << 12;
                    SpriteGroup_SubmitSprite(s);
                }
            }
        }
        if (s->f6e0 > 1) {
            s32 i;
            for (i = 0; i < 31; i++) {
                if (s->f774[i + 31] != 0) {
                    SpriteGroup_SelectSprite(s, panel1, 0, 0x23);
                    s->f258 = (s->f774[i + 31] + 1) << 12;
                    s->f25c = (i * 5 + 0x21) << 12;
                    SpriteGroup_SubmitSprite(s);
                }
            }
        }
    }

    x = 0x22;
    switch (s->f874) {
    case 0:
        {
            s32 i;
            for (i = 0; i < 6; i++) {
                SpriteGroup_SelectSprite(s, panel0, 0, 6 - i);
                s->f258 = x << 12;
                s->f25c = 0x14000;
                SpriteGroup_SubmitSprite(s);
                x += 0x1e;
            }
        }
        break;
    case 6:
        {
            s32 i;
            for (i = 0; i < 3; i++) {
                SpriteGroup_SelectSprite(s, panel0, 0, 3 - i);
                s->f258 = x << 12;
                s->f25c = 0x14000;
                SpriteGroup_SubmitSprite(s);
                x += 0x3c;
            }
        }
        break;
    case 1:
        {
            s32 i;
            for (i = 0; i < 6; i++) {
                SpriteGroup_SelectSprite(s, panel0, 0, 8 - i);
                s->f258 = x << 12;
                s->f25c = 0x10000;
                SpriteGroup_SubmitSprite(s);
                SpriteGroup_SelectSprite(s, panel0, 0, 0);
                s->f258 = x << 12;
                s->f25c = 0x18000;
                SpriteGroup_SubmitSprite(s);
                x += 0x1e;
            }
        }
        break;
    case 2:
        {
            s32 i;
            for (i = 0; i < 4; i++) {
                SpriteGroup_SelectSprite(s, panel0, 0, i * 3);
                s->f258 = x << 12;
                s->f25c = 0x18000;
                SpriteGroup_SubmitSprite(s);
                x += 0x1e;
            }
        }
        SpriteGroup_SelectSprite(s, panel0, 0, 1);
        s->f258 = x << 12;
        s->f25c = 0x10000;
        SpriteGroup_SubmitSprite(s);
        SpriteGroup_SelectSprite(s, panel0, 0, 2);
        s->f258 = x << 12;
        s->f25c = 0x18000;
        SpriteGroup_SubmitSprite(s);
        x += 0x1e;
        SpriteGroup_SelectSprite(s, panel0, 0, 1);
        s->f258 = x << 12;
        s->f25c = 0x10000;
        SpriteGroup_SubmitSprite(s);
        SpriteGroup_SelectSprite(s, panel0, 0, 5);
        s->f258 = x << 12;
        s->f25c = 0x18000;
        SpriteGroup_SubmitSprite(s);
        break;
    case 3:
        {
            s32 i;
            for (i = 0; i < 6; i++) {
                SpriteGroup_SelectSprite(s, panel0, 0, i);
                s->f258 = x << 12;
                s->f25c = 0x14000;
                SpriteGroup_SubmitSprite(s);
                x += 0x1e;
            }
        }
        break;
    case 4:
        {
            s32 i;
            for (i = 0; i < 5; i++) {
                if (i != 0) {
                    SpriteGroup_SelectSprite(s, panel0, 0, i * 2);
                    s->f258 = x << 12;
                    s->f25c = 0x10000;
                    SpriteGroup_SubmitSprite(s);
                }
                SpriteGroup_SelectSprite(s, panel0, 0, 0);
                s->f258 = x << 12;
                s->f25c = 0x18000;
                SpriteGroup_SubmitSprite(s);
                x += 0x1e;
            }
        }
        SpriteGroup_SelectSprite(s, panel0, 0, 1);
        s->f258 = x << 12;
        s->f25c = 0xc000;
        SpriteGroup_SubmitSprite(s);
        SpriteGroup_SelectSprite(s, panel0, 0, 0);
        s->f258 = x << 12;
        s->f25c = 0x13000;
        SpriteGroup_SubmitSprite(s);
        SpriteGroup_SelectSprite(s, panel0, 0, 0);
        s->f258 = x << 12;
        s->f25c = 0x1b000;
        SpriteGroup_SubmitSprite(s);
        break;
    case 5:
        {
            s32 i;
            for (i = 0; i < 4; i++) {
                if (i != 0) {
                    SpriteGroup_SelectSprite(s, panel0, 0, i);
                    s->f258 = x << 12;
                    s->f25c = 0x10000;
                    SpriteGroup_SubmitSprite(s);
                }
                SpriteGroup_SelectSprite(s, panel0, 0, 0);
                s->f258 = x << 12;
                s->f25c = 0x18000;
                SpriteGroup_SubmitSprite(s);
                x += 0x1e;
            }
        }
        break;
    }

    SpriteGroup_SelectSprite(s, panel0, 0, 0x12);
    s->f258 = 0x1a000;
    s->f25c = 0x70000;
    SpriteGroup_SubmitSprite(s);
    SpriteGroup_SelectSprite(s, panel0, 0, 0x10);
    s->f258 = 0x1a000;
    s->f25c = 0x78000;
    SpriteGroup_SubmitSprite(s);
    SpriteGroup_SelectSprite(s, panel0, 0, (s32)s->f770[0] / 10 + 0x10);
    s->f258 = 0x1a000;
    s->f25c = 0x80000;
    SpriteGroup_SubmitSprite(s);
    SpriteGroup_SelectSprite(s, panel0, 0, (s32)s->f770[0] % 10 + 0x10);
    s->f258 = 0x1a000;
    s->f25c = 0x88000;
    SpriteGroup_SubmitSprite(s);

    y = (s->f772[0] < 10) ? 0x5c : 0x56;
    y2 = y;
    if (s->f772[0] == 1 || s->f772[0] == 11) {
        y2 += 2;
    }
    if (s->f772[0] > 9) {
        SpriteGroup_SelectSprite(s, panel0, 0, 0x11);
        s->f258 = 0x1a000;
        s->f25c = y2 << 12;
        SpriteGroup_SubmitSprite(s);
        y += 6;
        y2 += 6;
    }
    SpriteGroup_SelectSprite(s, panel0, 0, (s32)s->f772[0] % 10 + 0x10);
    s->f258 = 0x1a000;
    s->f25c = y2 << 12;
    SpriteGroup_SubmitSprite(s);
    SpriteGroup_SelectSprite(s, panel0, 0, 0xf);
    s->f258 = 0x1a000;
    s->f25c = (y + 10) << 12;
    SpriteGroup_SubmitSprite(s);

    if (s->f6e0 > 1) {
        SpriteGroup_SelectSprite(s, panel1, 0, 0x12);
        s->f258 = 0x1a000;
        s->f25c = 0x60000;
        SpriteGroup_SubmitSprite(s);
        SpriteGroup_SelectSprite(s, panel1, 0, 0x10);
        s->f258 = 0x1a000;
        s->f25c = 0x68000;
        SpriteGroup_SubmitSprite(s);
        SpriteGroup_SelectSprite(s, panel1, 0, (s32)s->f770[1] / 10 + 0x10);
        s->f258 = 0x1a000;
        s->f25c = 0x70000;
        SpriteGroup_SubmitSprite(s);
        SpriteGroup_SelectSprite(s, panel1, 0, (s32)s->f770[1] % 10 + 0x10);
        s->f258 = 0x1a000;
        s->f25c = 0x78000;
        SpriteGroup_SubmitSprite(s);

        y = (s->f772[1] < 10) ? 0x4c : 0x46;
        y2 = y;
        if (s->f772[1] == 1 || s->f772[1] == 11) {
            y2 += 2;
        }
        if (s->f772[1] > 9) {
            SpriteGroup_SelectSprite(s, panel1, 0, 0x11);
            s->f258 = 0x1a000;
            s->f25c = y2 << 12;
            SpriteGroup_SubmitSprite(s);
            y += 6;
            y2 += 6;
        }
        SpriteGroup_SelectSprite(s, panel1, 0, (s32)s->f772[1] % 10 + 0x10);
        s->f258 = 0x1a000;
        s->f25c = y2 << 12;
        SpriteGroup_SubmitSprite(s);
        SpriteGroup_SelectSprite(s, panel1, 0, 0xf);
        s->f258 = 0x1a000;
        s->f25c = (y + 10) << 12;
        SpriteGroup_SubmitSprite(s);

        SpriteGroup_SelectSprite(s, 1, 0, (s->f6c4 == 0) ? 0x20 : 0x1f);
        s->f258 = 0x100000;
        s->f25c = 0;
        SpriteGroup_SubmitSprite(s);

        if (s->f6e8 != 0) {
            SpriteGroup_SelectSprite(s, 1, 0, (s->f6c4 == 1) ? 0x22 : 0x21);
            s->f258 = 0x100000;
            s->f25c = 0xc0000;
            SpriteGroup_SubmitSprite(s);

            if (s->f6ec != 0) {
                x = 0xb8;
                for (i = 0; i <= s->f6e8; i++) {
                    SpriteGroup_SelectSprite(s, panel1, 0, i + 0x1b);
                    s->f284 = 2;
                    s->f258 = x << 12;
                    s->f25c = 0x60000;
                    SpriteGroup_SubmitSprite(s);
                    x -= 0x28;
                }
            }
        }
        SpriteGroup_FlushPanel(s, panel1);
    }

    SpriteGroup_FlushPanel(s, panel0);
}
