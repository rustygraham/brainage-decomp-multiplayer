#include "game/ui_framework.h"
#include "game/engine.h"
#include "sdk/nitro.h"
typedef unsigned char u8;
typedef unsigned short u16;
typedef unsigned int u32;
typedef int s32;

typedef struct {
    u32 f00;
    u32 f04;
    u32 f08;
    u32 f0c;
    u32 f10;
    u32 f14;
    u32 f18;
    u32 f1c;
    u32 f20;
    u32 f24;
    u32 f28;
    u32 f2c;
    u32 f30;
    u32 f34;
    u32 f38;
    u32 f3c;
    u32 f40;
    u8 pad44[0x24];
    u32 f68;
    u32 f6c;
    u32 f70;
    u32 f74;
    u32 f78;
    u32 f7c;
    u8 pad80[0x18];
    void *buf_98;
    u32 f9c;
    u32 fa0;
    u8 pada4[0x2c];
    u32 fd0;
    u32 fd4;
    u32 fd8;
    u32 fdc;
    u32 fe0;
} ReadScroll;

typedef struct {
    u8 pad0[0x258];
    s32 pos_x;
    s32 pos_y;
    u8 pad260[0x24];
    s32 field_284;
    u8 pad288[0x43c];
    s32 sel;
    u8 pad6c8[0x18];
    void *canvas_main;
    void *canvas_sub;
    u8 pad6e8[0x190];
    s32 page;
    s32 last_page;
    s32 has_end_btn;
    s32 arr_884[100];
    s32 arr_a14[100];
    s32 flag_ba4;
    u8 padba8[0xc];
    s32 total_chars;
} ReadScene;


extern void TextBox_SetFont(ReadScroll *s, u32 a1);
extern void TextBox_InitSurface(ReadScroll *s, u32 a1, u32 a2);
extern void TextBox_Clear(ReadScroll *s);
extern void ReadingAloud_UploadPagesToVram(ReadScene *s);

void ReadingAloud_UploadPagesToVram(ReadScene *s) {
    if (s->canvas_main != 0) {
        GX_LoadBG1Char(Canvas_GetPixelBuffer(s->canvas_main), 0, 0x6000);
    }
    if (s->canvas_sub != 0) {
        GXS_LoadBG1Char(Canvas_GetPixelBuffer(s->canvas_sub), 0, 0x6000);
    }
}

s32 ReadingAloud_IsPageFlippedTooFast(ReadScene *s) {
    if (s->flag_ba4 != 0) {
        s32 idx = s->page;
        if ((s->arr_884[idx] * 600) / s->arr_a14[idx] >= 500) {
            return 1;
        }
    }
    return 0;
}

void ReadingAloud_RecordScore(ReadScene *s, s32 frames) {
    s32 sec;
    g_LastResultFrames = Math_MinInt(frames, 35999);
    sec = Math_MaxInt(frames, 1);
    g_LastResultScore = Math_MinInt((s->total_chars * 600) / sec, 65535);
}

ReadScroll *TextBox_Create(ReadScroll *s, u32 a1, u32 a2, u32 a3, u32 a4, u32 a5, u32 a6, u32 a7, u32 a8, u32 a9, u32 a10, u32 a11, u32 a12, u32 a13, u32 a14) {
    s->f00 = a1;
    s->f04 = s->f00;
    s->f78 = a2;
    s->f68 = s->f78;
    s->f0c = s->f68;
    s->f70 = a3;
    s->f7c = s->f70;
    s->f6c = s->f7c;
    s->f10 = s->f6c;
    s->f14 = a4;
    s->f18 = a5;
    s->f1c = a7;
    s->f20 = a6;
    s->f24 = a6;
    s->f28 = a10;
    s->f2c = 0;
    s->f38 = a12;
    s->buf_98 = 0;
    s->fa0 = 0;
    s->f9c = 0;
    s->fd0 = 0;
    s->fd4 = 0;
    s->fd8 = 0;
    s->fe0 = 0;
    s->f3c = a13;
    s->f40 = a14;
    TextBox_SetFont(s, a11);
    TextBox_InitSurface(s, a8, a9);
    TextBox_Clear(s);
    return s;
}

ReadScroll *TextBox_Destroy(ReadScroll *s) {
    if (s->buf_98 != 0) {
        AppHeap_FreeArray(s->buf_98);
    }
    return s;
}
