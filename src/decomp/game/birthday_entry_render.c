#include "game/save_system.h"
#include "sdk/nnsys.h"
#include "game/doc_dialog.h"
#include "game/recognition.h"
#include "game/ui_framework.h"
typedef unsigned char u8;
typedef unsigned short u16;
typedef unsigned int u32;
typedef int s32;

typedef struct {
    u8 pad0[0x250];
    void *f250;
    s32 f254;
    s32 f258;
    s32 f25c;
    u8 pad260[8];
    s32 f268;
    u8 pad26c[0x24];
    u8 sub_290[0x424];
    s32 f6b4;
    s32 f6b8;
    s32 f6bc;
    s32 f6c0;
    s32 f6c4;
    s32 f6c8;
    s32 f6cc;
    s32 f6d0;
    s32 f6d4;
    s32 f6d8;
    s32 f6dc;
    DocDialog *f6e0;
    s32 f6e4;
    HwrMgr *obj_6e8;
    s32 pad6ec;
    s32 slot_6f0;
    s32 tens_6f4;
    s32 ones_6f8;
} Obj348C0;

extern ProfileHeaderBlock **g_ProfileHeaderSaves[5];
extern const MonthDaysTable g_DaysPerMonthTable;


void BirthdayEntry_RenderFrame(Obj348C0 *s) {
    if (s->f6dc == 0) {
        if (s->f6b4 == 0 || s->f6b4 == 100) {
            switch ((int)(s->f6e0->textState == 1)) {
            case 0:
                if (s->f6c0 == 0) {
                    goto not_one_1;
                }
            default:
                SpriteGroup_SelectSprite(s, 1, 1, (s->f6c4 == 2) ? 5 : 4);
                break;
            not_one_1:
                SpriteGroup_SelectSprite(s, 1, 1, 0xb);
                break;
            }
        } else {
            if (s->f6d0 != 0) {
                SpriteGroup_SelectSprite(s, 1, 1, (s->f6c4 == 2) ? 3 : 2);
            } else {
                SpriteGroup_SelectSprite(s, 1, 1, 0xa);
            }
        }
        s->f268 = 1;
        NNS_G2dSetCellAnimationCurrentFrame(s->f250, 0x1000);
        s->f258 = 0x100000;
        s->f25c = 0xc0000;
        SpriteGroup_SubmitSprite(s);
        if (s->f6d4 != 0) {
            SpriteGroup_SelectSprite(s, 1, 0, (s->f6d8 != 0) ? 0x16 : 0x15);
            s->f268 = 1;
            NNS_G2dSetCellAnimationCurrentFrame(s->f250, 0x1000);
            s->f258 = 0x80000;
            s->f25c = 0x60000;
            SpriteGroup_SubmitSprite(s);
            SpriteGroup_SelectSprite(s, 1, 0, (s->f6c4 == 1) ? 0x11 : 0x10);
            s->f258 = 0x80000;
            s->f25c = 0x60000;
            SpriteGroup_SubmitSprite(s);
        }
    } else {
        if (s->f6b4 == 0 || s->f6b4 == 100) {
            switch ((int)(s->f6e0->textState == 1)) {
            case 0:
                if (s->f6c0 == 0) {
                    goto not_one_2;
                }
            default:
                SpriteGroup_SelectSprite(s, 1, 1, (s->f6c4 == 2) ? 5 : 4);
                break;
            not_one_2:
                SpriteGroup_SelectSprite(s, 1, 1, 0xb);
                break;
            }
        } else {
            if (s->f6d0 != 0) {
                SpriteGroup_SelectSprite(s, 1, 1, (s->f6c4 == 1) ? 3 : 2);
            } else {
                SpriteGroup_SelectSprite(s, 1, 1, 0xa);
            }
        }
        s->f268 = 1;
        NNS_G2dSetCellAnimationCurrentFrame(s->f250, 0x1000);
        s->f258 = 0x100000;
        s->f25c = 0xc0000;
        SpriteGroup_SubmitSprite(s);
        if (s->f6d4 != 0) {
            SpriteGroup_SelectSprite(s, 1, 0, (s->f6c4 == 0) ? 0x11 : 0x10);
            s->f258 = 0x80000;
            s->f25c = 0x60000;
            SpriteGroup_SubmitSprite(s);
        }
    }
    SpriteGroup_FlushPanel(s, 1);
}
