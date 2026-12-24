#include "game/save_system.h"
#include "sdk/nitro.h"
#include "sdk/nnsys.h"
#include "game/ui_framework.h"
#include "game/engine.h"
typedef unsigned char u8;
typedef signed char s8;
typedef unsigned short u16;
typedef signed short s16;
typedef unsigned int u32;
typedef signed int s32;

typedef struct {
    u8 pad0[0x708];
    s32 f708;
} SubObj3417C;

typedef struct {
    u8 pad0[0x250];
    void *f250;
    s32 f254;
    s32 f258;
    s32 f25c;
    u8 pad260[8];
    s32 f268;
    u8 pad26c[0x18];
    s32 f284;
    u8 pad288[8];
    u8 btn_mgr[0x410];
    s32 f6a0;
    s32 f6a4;
    s32 f6a8;
    s32 f6ac;
    s32 f6b0;
    s32 state;
    s32 timer;
    s32 f6bc;
    s32 f6c0;
    s32 f6c4;
    s32 f6c8;
    s32 f6cc;
    s32 f6d0;
    SubObj3417C *f6d4;
} Obj3417C;

extern SaveDate g_CurrentDate;
extern ProfileHeaderBlock **g_ProfileHeaderSaves[5];
extern void **g_SignatureSaves[5];

extern s32 SignatureSave_Write(void *w, s32 slot);
extern s32 ProfileHeaderSave_Write(void *w, s32 slot);

void ProfileConfirm_RenderFrame(Obj3417C *s) {
    s32 val;

    switch (s->f6d4->f708 == 4) {
    default:
        SpriteGroup_SelectSprite(s, 1, 1, (s->f6c4 == 0) ? 3 : 2);
        break;
    case 0:
        SpriteGroup_SelectSprite(s, 1, 1, (s->f6c4 == 0) ? 5 : 4);
        break;
    }

    s->f268 = 1;
    NNS_G2dSetCellAnimationCurrentFrame(s->f250, 0x1000);
    s->f258 = 0x100000;
    s->f25c = 0xc0000;
    SpriteGroup_SubmitSprite(s);

    SpriteGroup_SelectSprite(s, 1, 0, (s->f6c4 == 1) ? 0x1e : 0x1d);
    s->f258 = 0x100000;
    s->f25c = 0;
    SpriteGroup_SubmitSprite(s);

    SpriteGroup_SelectSprite(s, 1, 0, 0x1a);
    s->f284 = 1;
    s->f258 = 0x80000;
    s->f25c = 0x60000;
    SpriteGroup_SubmitSprite(s);

    val = (*g_ProfileHeaderSaves[4])->birthYear;
    if (val < 2000) {
        SpriteGroup_SelectSprite(s, 1, 0, 0x18);
    } else {
        SpriteGroup_SelectSprite(s, 1, 0, 0x19);
    }
    s->f258 = 0x80000;
    s->f25c = 0x60000;
    s->f284 = 1;
    SpriteGroup_SubmitSprite(s);

    SpriteGroup_SelectSprite(s, 1, 0, (val % 100) / 10 + 2);
    s->f284 = 1;
    s->f258 = 0xf000;
    s->f25c = 0x85000;
    SpriteGroup_SubmitSprite(s);

    SpriteGroup_SelectSprite(s, 1, 0, val % 10 + 2);
    s->f284 = 1;
    s->f258 = 0xf000;
    s->f25c = 0x9b000;
    SpriteGroup_SubmitSprite(s);

    val = (*g_ProfileHeaderSaves[4])->birthMonth;
    if (val / 10 != 0) {
        SpriteGroup_SelectSprite(s, 1, 0, val / 10 + 2);
        s->f258 = 0x63000;
        s->f25c = 0x85000;
        s->f284 = 1;
        SpriteGroup_SubmitSprite(s);
    }
    SpriteGroup_SelectSprite(s, 1, 0, val % 10 + 2);
    s->f258 = 0x63000;
    s->f25c = 0x9b000;
    s->f284 = 1;
    SpriteGroup_SubmitSprite(s);

    val = (*g_ProfileHeaderSaves[4])->birthDay;
    if (val / 10 != 0) {
        SpriteGroup_SelectSprite(s, 1, 0, val / 10 + 2);
        s->f258 = 0x39000;
        s->f25c = 0x85000;
        s->f284 = 1;
        SpriteGroup_SubmitSprite(s);
    }
    SpriteGroup_SelectSprite(s, 1, 0, val % 10 + 2);
    s->f258 = 0x39000;
    s->f25c = 0x9b000;
    s->f284 = 1;
    SpriteGroup_SubmitSprite(s);

    SpriteGroup_FlushPanel(s, 1);
}

void ProfileConfirm_SaveNewProfile(Obj3417C *s) {
    s32 slot = g_ActiveSaveSlot;
    SaveDate d;
    s32 res;

    REG_DISPCNT_SUB = (REG_DISPCNT_SUB & ~0x1f00U) | 0x1f00U;
    d = g_CurrentDate;

    (*g_ProfileHeaderSaves[4])->isLeftHanded = g_IsLeftHanded;
    (*g_ProfileHeaderSaves[4])->isUsed = 1;
    (*g_ProfileHeaderSaves[4])->hasSignature = 1;
    (*g_ProfileHeaderSaves[4])->createdYear = d.year;
    (*g_ProfileHeaderSaves[4])->createdMonth = d.month;
    (*g_ProfileHeaderSaves[4])->createdDay = d.day;

    res = SignatureSave_Write(g_SignatureSaves[4], slot);
    ProfileHeaderSave_Write(g_ProfileHeaderSaves[4], slot);
    if (res == 3) {
        g_ProfileSlotExists[slot] = 1;
    }

    MI_CpuCopy8(*g_ProfileHeaderSaves[4], *g_ProfileHeaderSaves[slot], 0x10);
    MI_CpuCopy8(*g_SignatureSaves[4], *g_SignatureSaves[slot], 0x700);

    REG_DISPCNT_SUB = (REG_DISPCNT_SUB & ~0x1f00U) | 0x1700U;
}
