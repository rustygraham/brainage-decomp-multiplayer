#include "game/save_system.h"
#include "game/doc_dialog.h"
#include "game/scene_ids.h"
#include "sdk/nitro.h"
#include "sdk/nnsys.h"
#include "game/ui_framework.h"
#include "game/engine.h"
typedef unsigned char u8;
typedef unsigned short u16;
typedef unsigned int u32;
typedef int s32;

typedef struct {
    u32 hour;
    u32 minute;
    u32 second;
    u32 pad;
} RTCTime;

typedef struct {
    u8 pad0[0x250];
    void *f250;
    s32 pad254;
    s32 f258;
    s32 f25c;
    u8 pad260[8];
    s32 f268;
    u8 pad26c[0x24];
    u8 btn_290[0x410];
    s32 f6a0;
    s32 f6a4;
    s32 f6a8;
    s32 pad6ac;
    s32 f6b0;
    s32 f6b4;
    s32 f6b8;
    s32 f6bc;
    s32 f6c0;
    s32 f6c4;
    s32 f6c8;
    u8 buf_6cc[10][0x400];
    s32 f2ecc;
    s32 f2ed0;
    s32 f2ed4;
    s32 f2ed8;
    s32 f2edc;
    s32 f2ee0;
    DocDialog *doc;
    s32 f2ee8;
    u8 pad2eec[0x7e0];
    s32 f36cc;
} Scene40;

extern u16 g_PadHeld;


static inline void *get_sub_obj_char_ptr(void) {
    return HW_DB_OBJ_VRAM;
}

void TimeConfirm_RenderFrame(Scene40 *s) {
    SaveDate date;
    RTCTime time;
    u8 *src;
    u8 *dst;

    if (s->f6b4 == 3) {
        return;
    }

    RTC_GetDate(&date);
    RTC_GetTime(&time);

    if (s->f2ed8 != 0) {
        src = s->buf_6cc[date.year / 10];
        dst = (u8 *)get_sub_obj_char_ptr();
        {
            s32 i;
            for (i = 0; i < 4; i++) {
                MIi_CpuCopy32(src, dst, 0xc0);
                src += 0xc0;
                dst += 0x400;
            }
        }
        src = s->buf_6cc[date.year % 10];
        dst = (u8 *)get_sub_obj_char_ptr() + 0xc0;
        {
            s32 i;
            for (i = 0; i < 4; i++) {
                MIi_CpuCopy32(src, dst, 0xc0);
                src += 0xc0;
                dst += 0x400;
            }
        }
        src = s->buf_6cc[date.month / 10];
        dst = (u8 *)get_sub_obj_char_ptr() + 0x180;
        {
            s32 i;
            for (i = 0; i < 4; i++) {
                MIi_CpuCopy32(src, dst, 0xc0);
                src += 0xc0;
                dst += 0x400;
            }
        }
        src = s->buf_6cc[date.month % 10];
        dst = (u8 *)get_sub_obj_char_ptr() + 0x240;
        {
            s32 i;
            for (i = 0; i < 4; i++) {
                MIi_CpuCopy32(src, dst, 0xc0);
                src += 0xc0;
                dst += 0x400;
            }
        }
        src = s->buf_6cc[date.day / 10];
        dst = (u8 *)get_sub_obj_char_ptr() + 0x300;
        {
            s32 i;
            for (i = 0; i < 4; i++) {
                MIi_CpuCopy32(src, dst, 0xc0);
                src += 0xc0;
                dst += 0x400;
            }
        }
        src = s->buf_6cc[date.day % 10];
        dst = (u8 *)get_sub_obj_char_ptr() + 0x1000;
        {
            s32 i;
            for (i = 0; i < 4; i++) {
                MIi_CpuCopy32(src, dst, 0xc0);
                src += 0xc0;
                dst += 0x400;
            }
        }
        src = s->buf_6cc[time.hour / 10];
        dst = (u8 *)get_sub_obj_char_ptr() + 0x10c0;
        {
            s32 i;
            for (i = 0; i < 4; i++) {
                MIi_CpuCopy32(src, dst, 0xc0);
                src += 0xc0;
                dst += 0x400;
            }
        }
        src = s->buf_6cc[time.hour % 10];
        dst = (u8 *)get_sub_obj_char_ptr() + 0x1180;
        {
            s32 i;
            for (i = 0; i < 4; i++) {
                MIi_CpuCopy32(src, dst, 0xc0);
                src += 0xc0;
                dst += 0x400;
            }
        }
        src = s->buf_6cc[time.minute / 10];
        dst = (u8 *)get_sub_obj_char_ptr() + 0x1240;
        {
            s32 i;
            for (i = 0; i < 4; i++) {
                MIi_CpuCopy32(src, dst, 0xc0);
                src += 0xc0;
                dst += 0x400;
            }
        }
        src = s->buf_6cc[time.minute % 10];
        dst = (u8 *)get_sub_obj_char_ptr() + 0x1300;
        {
            s32 i;
            for (i = 0; i < 4; i++) {
                MIi_CpuCopy32(src, dst, 0xc0);
                src += 0xc0;
                dst += 0x400;
            }
        }
    }

    if (s->f2ed8 != 0) {
        SpriteGroup_SelectSprite(s, 1, 0, 0);
        s->f258 = 0x80000;
        s->f25c = 0x60000;
        SpriteGroup_SubmitSprite(s);

        if (date.month < 10 && date.day < 10) {
            SpriteGroup_SelectSprite(s, 1, 0, 1);
        } else if (date.month < 10 && date.day > 9) {
            SpriteGroup_SelectSprite(s, 1, 0, 2);
        } else if (date.month > 9 && date.day < 10) {
            SpriteGroup_SelectSprite(s, 1, 0, 3);
        } else {
            SpriteGroup_SelectSprite(s, 1, 0, 4);
        }
        s->f258 = 0x80000;
        s->f25c = 0x60000;
        SpriteGroup_SubmitSprite(s);

        if (time.hour < 10) {
            SpriteGroup_SelectSprite(s, 1, 0, 5);
        } else {
            SpriteGroup_SelectSprite(s, 1, 0, 6);
        }
        s->f268 = 1;
        NNS_G2dSetCellAnimationCurrentFrame(s->f250, 0x1000);
        s->f258 = 0x80000;
        s->f25c = 0x60000;
        SpriteGroup_SubmitSprite(s);

        SpriteGroup_SelectSprite(s, 1, 0, (s->f6c4 == 1) ? 8 : 7);
        s->f258 = 0x80000;
        s->f25c = 0x60000;
        SpriteGroup_SubmitSprite(s);

        SpriteGroup_SelectSprite(s, 1, 0, (s->f6c4 == 2) ? 10 : 9);
        s->f258 = 0x80000;
        s->f25c = 0x60000;
        SpriteGroup_SubmitSprite(s);
    } else if (g_CurSceneId == SCENE_TIME_CONFIRM) {
        REG_DISPCNT_SUB = (REG_DISPCNT_SUB & ~0x1f00U) | 0x1200U;
        if (s->f2ee8 != 0) {
            REG_DISPCNT_SUB = (REG_DISPCNT_SUB & ~0x1f00U) | 0x1600U;
            SpriteGroup_SelectSprite(s, 1, 2, 0x17);
            s->f258 = 0x100000;
            s->f25c = 0xc0000;
            s->f268 = 1;
            NNS_G2dSetCellAnimationCurrentFrame(s->f250, 0x1000);
            SpriteGroup_SubmitSprite(s);

            SpriteGroup_SelectSprite(s, 1, 2, 0x18);
            s->f258 = 0x80000;
            s->f25c = 0x60000;
            s->f268 = 1;
            NNS_G2dSetCellAnimationCurrentFrame(s->f250, 0x1000);
            SpriteGroup_SubmitSprite(s);
        }
    }

    SpriteGroup_SelectSprite(s, 1, 1, (s->f6c4 == 0) ? 1 : 0);
    s->f258 = 0x100000;
    s->f25c = 0;
    SpriteGroup_SubmitSprite(s);

    switch ((int)(s->doc->textState == 1)) {
    case 0:
        if (s->f6c0 == 0) {
            goto not_ready;
        }
    default:
        if (s->f2ed0 == 0) {
            SpriteGroup_SelectSprite(s, 1, 1, (s->f6c4 == 3) ? 5 : 4);
            break;
        }
    not_ready:
        SpriteGroup_SelectSprite(s, 1, 1, 0xb);
        break;
    }

    s->f268 = 1;
    NNS_G2dSetCellAnimationCurrentFrame(s->f250, 0x1000);
    s->f258 = 0x100000;
    s->f25c = 0xc0000;
    SpriteGroup_SubmitSprite(s);
    SpriteGroup_FlushPanel(s, 1);
}

Scene40 *DebugFillSave_Create(Scene40 *s) {
    SpriteGroup_Construct(s);
    TouchBtnMgr_Construct(s->btn_290);
    s->f36cc = 0;
    if (g_PadHeld & 2) {
        s->f36cc = 1;
    } else if (g_PadHeld & 0x400) {
        s->f36cc = 2;
    } else if (g_PadHeld & 0x800) {
        s->f36cc = 3;
    }
    return s;
}