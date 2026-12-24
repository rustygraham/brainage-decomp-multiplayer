#include "game/sudoku.h"
#include "sdk/msl.h"
#include "sdk/nitro.h"
#include "game/text_engine.h"
typedef unsigned char u8;
typedef signed char s8;
typedef unsigned short u16;
typedef unsigned int u32;
typedef int s32;

typedef struct {
    s8 x;
    s8 y;
} HintCell;

typedef struct {
    u8 pad0[0x6dc];
    s32 count_6dc;
    s32 pad6e0;
    void *text_6e4;
    u8 pad6e8[0x101bc];
    u8 sub_108a4[0x7b4];
    SudokuHintCell *cur_11058;
    u8 pad1105c[0xc68];
    HintCell hints_11cc4[3];
    u8 pad11cca[0x26];
    u8 *dst_11cf0;
    u8 *src_11cf4;
} Obj43658;

typedef struct {
    u8 b[3];
} Str3;

extern const Str3 data_020c6580;
extern const char data_020cb64c[];


void SudokuScene_DrawMistakeCounter(Obj43658 *s) {
    char buf[2];
    Str3 s3;

    TextMgr_ClearWindow(s->text_6e4, 1, 0);
    TextMgr_ClearWindow(s->text_6e4, 0, 0);
    sprintf(buf, data_020cb64c, s->count_6dc);
    s3 = data_020c6580;

    TextMgr_DrawMessageById(s->text_6e4, 0, 0xe5, -2, 1, 0, 0, 1, 0x60, 0x80);
    TextMgr_DrawString(s->text_6e4, 0, buf, -2, 0, 0, 0, 3, 0x57, 0x80);
    TextMgr_DrawString(s->text_6e4, 0, (const char *)&s3, -2, 0x5e, 0, 0, 1, 0x60, 0x80);

    TextMgr_DrawMessageById(s->text_6e4, 1, 0xe5, -2, 1, 0, 0, 1, 0x60, 0x80);
    TextMgr_DrawString(s->text_6e4, 1, buf, -2, 0, 0, 0, 3, 0x57, 0x80);
    TextMgr_DrawString(s->text_6e4, 1, (const char *)&s3, -2, 0x5e, 0, 0, 1, 0x60, 0x80);
}
