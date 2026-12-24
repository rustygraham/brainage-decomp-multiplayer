#include "game/menus.h"
#include "game/engine.h"
#include "game/ui_framework.h"
#include "game/doc_dialog.h"
#include "sdk/nnsys.h"

typedef unsigned char u8;
typedef signed char s8;
typedef unsigned short u16;
typedef signed short s16;
typedef unsigned int u32;
typedef signed int s32;
typedef unsigned long long u64;
typedef signed long long s64;
typedef volatile u8 vu8;
typedef volatile u16 vu16;
typedef volatile u32 vu32;
typedef int BOOL;

typedef struct {
    u8 pad0[4];
    u8 b4;
    u8 b5;
} SaveInner;

typedef struct {
    SaveInner *inner;
} SaveWrapper;

typedef struct {
    u8 pad0[0x6d8];
    s32 idx;
    u8 b6dc;
    u8 b6dd;
} Obj3e250;

typedef struct {
    u8 pad0[4];
    u8 f04;
    u8 f05;
} SlotData3e;

typedef struct {
    SlotData3e *data;
} SlotWrap3e;

typedef struct {
    u8 base_00[0x250];
    void *obj_250;
    s32 pad254;
    s32 pos_x;
    s32 pos_y;
    u8 pad260[8];
    s32 field_268;
    u8 pad26c[0x24];
    u8 btn_290[0x424];
    s32 state_6b4;
    s32 state_6b8;
    s32 field_6bc;
    s32 field_6c0;
    s32 sel;
    s32 next_scene;
    void *obj_6cc;
    s32 anim_flag;
    s32 field_6d4;
    s32 slot;
    u8 val_6dc;
    u8 val_6dd;
} MenuScene3e;

void OptionSetup_RenderFrame(void *arg);
void OptionSetup_SaveChanges(void *arg);
extern void DocDialog_SetKawashimaAnim(void *p, s32 a1);
extern void DocDialog_StartTextFadeOut(void *p);
extern SaveWrapper *g_ProfileHeaderSaves[];
extern int ProfileHeaderSave_Write(SaveWrapper *w, int slot);

/* --- option_setup_update.c --- */
void OptionSetup_HandleSelect(OptionSetupScene *s);

void OptionSetup_Update(OptionSetupScene *s) {
    s32 touch = TouchBtnMgr_Update(s->btnMgr);
    OptionSetup_RenderFrame(s);
    DocDialog_Update(s->docDialog);
    switch (s->state) {
    case 0:
        if (s->timer == 0) {
            if (g_FadeMode == 0) {
                g_FadeMode = g_FadeNextMode;
                g_FadeDirection = 1;
                g_FadeScreenMask = 3;
                g_FadeDuration = 0x10;
                g_FadeTimer = 0;
            }
        } else {
            if ((g_FadeMode ? 0 : 1) != 0) {
                s->state++;
                s->timer = -1;
                s->field_6bc = 0;
                s->field_6c0 = 0;
            }
        }
        break;
    case 1:
        if (TouchBtnMgr_IsTriggered(s->btnMgr) != 0) {
            s->sel = touch;
            s->animFlag = 1;
            OptionSetup_HandleSelect(s);
        }
        break;
    case 2:
        if (s->timer > 15) {
            s->state++;
            s->timer = -1;
            s->field_6bc = 0;
            s->field_6c0 = 0;
        }
        break;
    case 3:
        if (s->timer == 0) {
            if (s->field_6d4 != 0) {
                if (g_FadeMode == 0) {
                    g_FadeMode = 4;
                    g_FadeDirection = 0;
                    g_FadeScreenMask = 3;
                    g_FadeDuration = 0x10;
                    g_FadeTimer = 0;
                }
            } else {
                if (g_FadeMode == 0) {
                    g_FadeMode = 3;
                    g_FadeDirection = 0;
                    g_FadeScreenMask = 3;
                    g_FadeDuration = 0x10;
                    g_FadeTimer = 0;
                }
            }
        } else {
            if ((g_FadeMode ? 0 : 1) != 0) {
                g_NextSceneId = s->nextScene;
            }
        }
        break;
    case 4:
        s->state = 2;
        s->timer = -1;
        DocDialog_StartTextFadeOut(s->docDialog);
        DocDialog_SetKawashimaAnim(s->docDialog, 10);
        break;
    }
    s->timer++;
}

void OptionSetup_HandleSelect(OptionSetupScene *s) {
    switch (s->sel) {
    case 0:
        s->state++;
        s->timer = -1;
        s->field_6bc = 0;
        s->field_6c0 = 0;
        s->field_6d4 = 1;
        s->nextScene = 0x49;
        Audio_PlaySfx(0);
        OptionSetup_SaveChanges(s);
        break;
    case 1:
        s->state = 4;
        s->timer = -1;
        s->nextScene = 0x4d;
        SpriteGroup_ResetSlotAnims(s, 1, 0);
        Audio_PlaySeq(0x11);
        break;
    case 2:
        s->state = 4;
        s->timer = -1;
        s->nextScene = 0x4c;
        SpriteGroup_ResetSlotAnims(s, 1, 0);
        Audio_PlaySeq(0x11);
        break;
    case 3:
    default:
        s->state = 4;
        s->timer = -1;
        s->nextScene = 0x59;
        Audio_PlaySeq(0x11);
        break;
    }
}

/* --- option_setup_save.c --- */
void OptionSetup_SaveChanges(void *arg) {
    Obj3e250 *obj = (Obj3e250 *)arg;
    s32 dirty = 0;
    u8 v = obj->b6dc;
    if (v != g_ProfileHeaderSaves[obj->idx]->inner->b5) {
        g_ProfileHeaderSaves[obj->idx]->inner->b5 = v;
        dirty = 1;
    }
    v = obj->b6dd;
    if (v != g_ProfileHeaderSaves[obj->idx]->inner->b4) {
        g_ProfileHeaderSaves[obj->idx]->inner->b4 = v;
        dirty = 1;
    }
    if (dirty) {
        ProfileHeaderSave_Write(g_ProfileHeaderSaves[obj->idx], obj->idx);
    }
}

/* --- option_erase_lifecycle_and_setup_render.c --- */
static inline void del_7b76c(void *p) {
    if (p != 0) {
        DocDialog_Destroy(p);
        AppHeap_FreeObj(p);
    }
}

void OptionSetup_RenderFrame(void *arg) {
    MenuScene3e *s = (MenuScene3e *)arg;
    SpriteGroup_SelectSprite(s, 1, 1, (s->sel == 0) ? 1 : 0);
    s->pos_x = 0x100000;
    s->pos_y = 0;
    SpriteGroup_SubmitSprite(s);

    if (s->sel != 1) {
        SpriteGroup_SelectSprite(s, 1, 0, 0);
    } else {
        SpriteGroup_SelectSprite(s, 1, 0, (s->anim_flag == 0) ? 2 : 1);
        s->field_268 = 1;
        NNS_G2dSetCellAnimationCurrentFrame(s->obj_250, 0x1000);
    }
    s->pos_x = 0xb4000;
    s->pos_y = 0x60000;
    SpriteGroup_SubmitSprite(s);

    if (s->sel != 2) {
        SpriteGroup_SelectSprite(s, 1, 0, 3);
    } else {
        SpriteGroup_SelectSprite(s, 1, 0, (s->anim_flag == 0) ? 5 : 4);
        s->field_268 = 1;
        NNS_G2dSetCellAnimationCurrentFrame(s->obj_250, 0x1000);
    }
    s->pos_x = 0x70000;
    s->pos_y = 0x60000;
    SpriteGroup_SubmitSprite(s);

    if (s->sel != 3) {
        SpriteGroup_SelectSprite(s, 1, 0, 6);
    } else {
        SpriteGroup_SelectSprite(s, 1, 0, (s->anim_flag == 0) ? 8 : 7);
        s->field_268 = 1;
        NNS_G2dSetCellAnimationCurrentFrame(s->obj_250, 0x1000);
    }
    s->pos_x = 0x2c000;
    s->pos_y = 0x60000;
    SpriteGroup_SubmitSprite(s);

    SpriteGroup_FlushPanel(s, 1);
}

MenuScene3e *OptionEraseData_Create(MenuScene3e *s) {
    SpriteGroup_Construct(s);
    TouchBtnMgr_Construct(s->btn_290);
    return s;
}

MenuScene3e *OptionEraseData_Destroy(MenuScene3e *s) {
    del_7b76c(s->obj_6cc);
    SpriteGroup_UnloadSlot(s, 1, 0);
    SpriteGroup_UnloadSlot(s, 1, 1);
    TouchBtnMgr_Destroy(s->btn_290);
    SpriteGroup_Destroy(s);
    return s;
}
