#include "game/scene_ids.h"
#include "sdk/nitro.h"
#include "sdk/nnsys.h"
#include "game/engine.h"
#include "game/ui_framework.h"
extern "C" {
typedef unsigned char u8;
typedef unsigned short u16;
typedef unsigned int u32;
typedef signed int s32;

typedef struct {
    s32 v[3];
} Arr3;

typedef struct {
    u8 pad0[0x20];
    s32 f_20;
    s32 f_24;
} CalObj;

typedef struct {
    u8 pad0[0x250];
    void *inst;
    u32 pad_254;
    s32 posX;
    s32 posY;
    u8 pad_260[8];
    s32 animFlag;
    u8 pad_26c[0x10];
    s32 f_27c;
    u32 pad_280;
    s32 f_284;
    u8 pad1[0x6c0 - 0x288];
    s32 f_6c0;
    s32 f_6c4;
    u8 pad2[0x6d0 - 0x6c8];
    s32 f_6d0;
    s32 f_6d4;
    s32 f_6d8;
    s32 f_6dc;
    u32 pad_6e0;
    s32 f_6e4;
    u32 pad_6e8;
    s32 f_6ec;
    s32 f_6f0;
    s32 f_6f4;
    s32 f_6f8[10];
    s32 f_720[13];
    s32 f_754;
    s32 f_758;
    s32 f_75c;
    s32 f_760;
    s32 f_764;
    s32 f_768;
    void *f_76c;
    s32 f_770;
    s32 f_774;
    s32 f_778;
    s32 f_77c;
    s32 f_780;
    void *f_784;
    u8 *f_788;
} Obj76;

extern s32 Math_WrapInt(s32 value, s32 low, s32 high);
extern void RecordGraph_RenderSprites(void *s);
extern void Calendar_UpdateAndRender(CalObj *s, s32 a1, s32 a2);
extern void DocDialog_Update(void *s);

extern const Arr3 data_020c7798;
extern const s32 data_020c7880[];
extern const s32 data_020c77a4[];
extern const s32 data_020c77fc[];
extern const s32 data_020c78a4[];
extern const s32 data_020c7838[];
extern const s32 data_020c77cc[];
extern const s32 data_020c78f4[];
extern CalObj *g_CalendarGlobal;

void GameSelect_RenderSprites(Obj76 *s) {
    s32 enabled;
    s32 start, end;
    Arr3 localArr;
    const s32 *tblA;
    const s32 *tblB;
    s32 mode;

    if (s->f_788 != 0) {
        s32 thresh = (g_PlayMode == PLAY_MODE_GRAPH_CHECK) ? 4 : 3;
        if (s->f_6d8 == -1 || (s->f_6d8 == thresh && s->f_6d8 != s->f_6d4)) {
            if (s->f_6d4 < thresh) {
                GXS_LoadOBJ(s->f_788, 0, 0x4000);
            } else {
                GXS_LoadOBJ(s->f_788 + 0x4000, 0, 0x4000);
            }
        }
        s->f_6d8 = s->f_6d4;
    }

    if (s->f_6d4 != 0) {
        SpriteGroup_SelectSprite(s, 1, 0, (s->f_77c != 0 || s->f_6e4 > 0) ? 0x30 : 0x2f);
    } else {
        SpriteGroup_SelectSprite(s, 1, 0, ((s->f_77c != 0 || s->f_6e4 > 0) && s->f_6ec == 0) ? 0x31 : 0x32);
    }
    s->posX = 0x80000;
    s->posY = 0x60000;
    SpriteGroup_SubmitSprite(s);
    SpriteGroup_SelectSprite(s, 1, 0, 0x2f);
    s->animFlag = 1;
    NNS_G2dSetCellAnimationCurrentFrame(s->inst, 0x1000);

    if (s->f_6d4 != s->f_6d0 - 3) {
        SpriteGroup_SelectSprite(s, 1, 0, (s->f_780 != 0 || s->f_6e4 < 0) ? 0x2c : 0x2b);
    } else {
        SpriteGroup_SelectSprite(s, 1, 0, ((s->f_780 != 0 || s->f_6e4 < 0) && s->f_6f0 == 0) ? 0x2d : 0x2e);
    }
    s->posX = 0x80000;
    s->posY = 0x60000;
    SpriteGroup_SubmitSprite(s);
    SpriteGroup_SelectSprite(s, 1, 0, 0x2b);
    s->animFlag = 1;
    NNS_G2dSetCellAnimationCurrentFrame(s->inst, 0x1000);

    if (s->f_770 != 0) {
        SpriteGroup_SelectSprite(s, 1, 1, (s->f_6c4 == 0x66) ? 0x20 : 0x1f);
    } else {
        SpriteGroup_SelectSprite(s, 1, 1, (s->f_6c4 == 0x66) ? 1 : 0);
    }
    s->posX = 0x100000;
    s->posY = 0;
    SpriteGroup_SubmitSprite(s);

    start = -(s->f_6e4 < 0);
    end = (s->f_6e4 > 0) ? 4 : 3;
    localArr = data_020c7798;
    mode = g_PlayMode;
    {
        bool is15 = true;
        if (mode != 1 && mode != 5) {
            is15 = false;
        }
        if (is15) {
            tblA = data_020c7880;
        } else if (mode == 2 || mode == 6) {
            tblA = (s->f_6f4 != 0) ? data_020c77a4 : data_020c77fc;
        } else {
            tblA = data_020c78a4;
        }
    }
    tblB = (mode == 1 || mode == 5) ? data_020c7838 : ((mode == 2 || mode == 6) ? data_020c77cc : data_020c78f4);

    for (s32 i = start; i < end; i++) {
        s32 gray;
#ifdef AVOID_UB
        s32 sb = 0;
#else
        s32 sb;
#endif
        s32 fp;
        s32 idx;

        switch (g_PlayMode) {
        case PLAY_MODE_GRAPH_CHECK: {
            enabled = s->f_6f8[Math_WrapInt(s->f_6d4 + i, 0, s->f_6d0 - 1)];
            gray = 0;
            idx = s->f_6d4 + i;
            if (s->f_774 == idx) {
                gray = 0;
            }
            break;
        }
        case PLAY_MODE_GRAPH_TRAINING:
        case PLAY_MODE_GRAPH_ALL: {
            enabled = s->f_6f8[Math_WrapInt(s->f_6d4 + i, 0, s->f_6d0 - 1)];
            gray = 0;
            idx = s->f_6d4 + i;
            if (s->f_6c4 == idx) {
                gray = 0;
            }
            break;
        }
        default:
            enabled = s->f_6f8[Math_WrapInt(s->f_6d4 + i, 0, s->f_6d0 - 1)];
            gray = s->f_720[Math_WrapInt(s->f_6d4 + i, 0, s->f_6d0 - 1)];
            idx = s->f_6d4 + i;
            break;
        }

        if (s->f_770 != 0) {
            sb = (s->f_6c4 == idx + 0x1f4);
            if (enabled != 0) {
                SpriteGroup_SelectSprite(s, 1, 0, sb ? 7 : 6);
            } else {
                SpriteGroup_SelectSprite(s, 1, 0, 0x2a);
            }
        } else {
            if (g_PlayMode == PLAY_MODE_GRAPH_TRAINING || g_PlayMode == PLAY_MODE_GRAPH_ALL) {
                SpriteGroup_SelectSprite(s, 1, 0, 0x2a);
            } else {
                sb = (s->f_6c4 == idx + 0x1f4);
                if (enabled != 0) {
                    SpriteGroup_SelectSprite(s, 1, 0, sb ? 1 : 0);
                } else {
                    SpriteGroup_SelectSprite(s, 1, 0, 0x2a);
                }
            }
        }

        s->posX = s->f_6e4 + ((0xc0 - i * 0x38) << 12);
        s->posY = 0x60000;
        s->animFlag = sb;
        if (sb != 0) {
            NNS_G2dSetCellAnimationCurrentFrame(s->inst, 0x1000);
        }
        s->f_284 = 1;
        s->f_27c = (gray != 0 && sb == 0) ? 0xa : 0;
        SpriteGroup_SubmitSprite(s);

        if (s->f_770 != 0) {
            sb = (s->f_774 == s->f_6d4 + i || s->f_778 == s->f_6d4 + i);
            if (s->f_774 == s->f_6d4 + i) {
                fp = 2;
            } else if (s->f_778 == s->f_6d4 + i) {
                fp = 3;
            } else {
                fp = 0;
            }
        } else {
            s32 cur = s->f_6d4 + i;
            sb = (s->f_6c4 == cur);
            if (s->f_6c4 == cur) {
                fp = (s->f_6dc != 0) ? 2 : 3;
            } else {
                fp = 0;
            }
        }

        for (s32 j = 1; j >= 0; j--) {
            if ((!sb || (sb && j == 0)) && localArr.v[j] > 0) {
                if (enabled != 0) {
                    s32 clamped = Math_WrapInt(s->f_6d4 + i, 0, s->f_6d0 - 1);
                    SpriteGroup_SelectSprite(s, 1, 0, tblB[tblA[clamped]] + j + fp);
                } else {
                    SpriteGroup_SelectSprite(s, 1, 0, j + 0x28);
                }
                s->posX = s->f_6e4 + ((0xc0 - i * 0x38) << 12);
                s->posY = 0x60000;
                s->animFlag = sb;
                if (sb != 0) {
                    NNS_G2dSetCellAnimationCurrentFrame(s->inst, 0x1000);
                }
                s->f_284 = 1;
                s->f_27c = (gray != 0 && !sb) ? 0xa : 0;
                SpriteGroup_SubmitSprite(s);
            }
        }
    }

    if (s->f_770 != 0) {
        bool neq;
        RecordGraph_RenderSprites(s->f_76c);
        neq = (s->f_764 != s->f_754 || s->f_768 != s->f_758);
        SpriteGroup_SelectSprite(s, 1, 0, (s->f_6c0 < 0) ? (neq ? 0x34 : 0x35) : (neq ? 0x33 : 0x36));
        s->posX = 0x80000;
        s->posY = 0x60000;
        SpriteGroup_SubmitSprite(s);

        neq = (s->f_764 != s->f_75c || s->f_768 != s->f_760);
        SpriteGroup_SelectSprite(s, 1, 0, (s->f_6c0 > 0) ? (neq ? 0x38 : 0x39) : (neq ? 0x37 : 0x3a));
        s->posX = 0x80000;
        s->posY = 0x60000;
        SpriteGroup_SubmitSprite(s);

        SpriteGroup_SelectSprite(s, 1, 0, 0x3c);
        s->posX = 0x80000;
        s->posY = 0x60000;
        SpriteGroup_SubmitSprite(s);
    } else if (g_PlayMode == PLAY_MODE_TRAINING) {
        s32 neq = (s->f_754 != g_CalendarGlobal->f_20 || s->f_758 != g_CalendarGlobal->f_24);
        SpriteGroup_SelectSprite(s, 1, 0, (s->f_6c0 < 0) ? (neq ? 0x34 : 0x35) : (neq ? 0x33 : 0x36));
        s->posX = 0x80000;
        s->posY = 0x60000;
        SpriteGroup_SubmitSprite(s);

        neq = (s->f_75c != g_CalendarGlobal->f_20 || s->f_760 != g_CalendarGlobal->f_24);
        SpriteGroup_SelectSprite(s, 1, 0, (s->f_6c0 > 0) ? (neq ? 0x38 : 0x39) : (neq ? 0x37 : 0x3a));
        s->posX = 0x80000;
        s->posY = 0x60000;
        SpriteGroup_SubmitSprite(s);

        SpriteGroup_SelectSprite(s, 1, 0, 0x3b);
        s->posX = 0x80000;
        s->posY = 0x60000;
        SpriteGroup_SubmitSprite(s);

        Calendar_UpdateAndRender(
            g_CalendarGlobal,
            (s->f_754 != g_CalendarGlobal->f_20 || s->f_758 != g_CalendarGlobal->f_24),
            (s->f_75c != g_CalendarGlobal->f_20 || s->f_760 != g_CalendarGlobal->f_24)
        );
    } else if (s->f_784 != 0) {
        DocDialog_Update(s->f_784);
    }

    SpriteGroup_FlushPanel(s, 1);
}
}
