#include "game/engine.h"
typedef unsigned char u8;
typedef int s32;

typedef struct {
    u8 pad0[0x290];
    u8 sub_290[0x424];
    s32 state_6b4;
    u8 pad6b8[0x18];
    s32 type_6d0;
    u8 pad6d4[0x18];
    s32 f6ec;
    s32 f6f0;
    s32 f6f4;
    s32 f6f8;
    s32 f6fc;
    s32 f700;
} Obj8209C;

extern const s32 data_020c7b24[15][6];
extern s32 g_LastResultMistakes;

extern void TouchBtnMgr_SetSize(void *p, s32 a1, s32 w, s32 h);
extern void TouchBtnMgr_SetPos(void *p, s32 a1, s32 x, s32 y);

void SpeedRankAnim_UpdateHitbox(Obj8209C *s) {
    s32 x, y, w, h;
    switch (s->type_6d0) {
    case 0:
        x = s->f6ec / 4096 + 0x14;
        y = s->f6f0 / 4096;
        w = 0x1c;
        h = 0x10;
        break;
    case 1:
        x = s->f6ec / 4096 + 0x14;
        y = s->f6f0 / 4096;
        w = 0x1c;
        h = 0x1c;
        break;
    case 2:
        x = s->f6ec / 4096 + 0x14;
        y = s->f6f0 / 4096 - 4;
        w = 0x1c;
        h = 0x24;
        break;
    case 3:
        x = s->f6ec / 4096 + 0x14;
        y = s->f6f0 / 4096;
        w = 0x1c;
        h = 0x78;
        break;
    case 4:
        if (s->state_6b4 < 2) {
            x = s->f6ec / 4096;
            y = s->f6f0 / 4096;
            w = 0xc;
            h = 0x1c;
        } else {
            x = s->f6ec / 4096;
            y = s->f6f0 / 4096;
            w = 0x20;
            h = 0x58;
        }
        break;
    case 5:
        x = s->f6ec / 4096 - 0x38;
        y = s->f6f0 / 4096;
        w = 0x38;
        h = 0x1c;
        break;
    }
    TouchBtnMgr_SetPos(s->sub_290, 0, x, y);
    TouchBtnMgr_SetSize(s->sub_290, 0, w, h);
}

void SpeedRankAnim_ResetPositions(Obj8209C *s) {
    switch (s->type_6d0) {
    case 0:
        s->f6ec = s->f6f4 = s->f6fc = 0x30000;
        s->f6f0 = s->f6f8 = 0xd8000;
        s->f700 = -0x18000;
        break;
    case 1:
        s->f6ec = s->f6f4 = s->f6fc = 0x38000;
        s->f6f0 = s->f6f8 = 0xe0000;
        s->f700 = -0x18000;
        break;
    case 2:
        s->f6ec = s->f6f4 = s->f6fc = 0x60000;
        s->f6f0 = s->f6f8 = 0xd8000;
        s->f700 = 0x28000;
        break;
    case 3:
        s->f6ec = s->f6f4 = s->f6fc = 0x82000;
        s->f6f0 = s->f6f8 = 0x100000;
        s->f700 = -0x100000;
        break;
    case 4:
        s->f6ec = s->f6f4 = 0xbe000;
        s->f6fc = 0xa0000;
        s->f6f0 = s->f6f8 = 0x100000;
        s->f700 = -0x64000;
        break;
    case 5:
        s->f6ec = s->f6f4 = s->f6fc = 0x68000;
        s->f6f0 = s->f6f8 = 0x60000;
        break;
    }
}

s32 Result_GetSpeedRank(s32 scene, s32 score) {
    s32 row = 0;
    s32 mode = 0;
    s32 ret = -1;
    s32 i;

    switch (scene) {
    case 0x11:
        mode = 2;
        break;
    case 0x10:
        row = 1;
        mode = 2;
        break;
    case 0x12:
        row = 2;
        mode = 2;
        break;
    case 0x6e:
        row = 3;
        break;
    case 0x2c:
        row = 4;
        mode = 2;
        break;
    case 0x47:
        row = 5;
        mode = 1;
        break;
    case 0x48:
        row = 6;
        mode = 1;
        break;
    case 0x2d:
        row = 7;
        break;
    case 0x44:
        row = 8;
        mode = 2;
        break;
    case 0x13:
        row = 9;
        mode = 2;
        break;
    case 0x20:
        row = 0xa;
        mode = 2;
        break;
    case 0x21:
        row = 0xb;
        mode = 2;
        break;
    case 0x7a:
    case 0x7b:
        if (g_LastResultMistakes >= 5) {
            return -1;
        }
        switch (g_LastResultCount) {
        case 0:
        case 1:
        default:
            row = 0xc;
            break;
        case 2:
            row = 0xd;
            break;
        case 3:
            row = 0xe;
            break;
        }
        mode = 2;
        break;
    }

    for (i = 0; i < 6; i++) {
        switch (mode) {
        case 0:
            if (score <= data_020c7b24[row][i]) {
                ret = i;
            }
            break;
        case 1:
            if (score == data_020c7b24[row][i]) {
                ret = i;
            }
            break;
        case 2:
            if (data_020c7b24[row][i] <= score) {
                ret = i;
            }
            break;
        }
        if (ret != -1) {
            break;
        }
    }
    return ret;
}
