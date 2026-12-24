#include "game/scene_ids.h"
#include "sdk/nitro.h"
#include "sdk/nnsys.h"
#include "game/doc_dialog.h"
#include "game/menus.h"
#include "game/ui_framework.h"
typedef unsigned char u8;
typedef signed char s8;
typedef unsigned short u16;
typedef short s16;
typedef unsigned int u32;
typedef int s32;


typedef struct {
    u16 a;
} Pal1;

extern const Pal1 data_020c64f8;
extern const s8 data_020cb230[];
extern const char data_020cb258[];
extern const s8 data_020cb280[];
extern const s8 data_020cb2ac[];
extern const char data_020cb2d0[];
extern const char data_020cb2f8[];
extern const s8 data_020cb318[];
extern const s8 data_020cb33c[];
extern const s8 data_020cb360[];
extern const s8 data_020cb384[];
extern const s8 data_020cb3a0[];

extern s32 g_FadeDuration;
extern s32 g_FadeTimer;
extern s32 g_NextSceneId;
extern s32 g_LastGameSceneId;
extern s32 g_PlayMode;
extern s32 g_AppMode;
extern s32 g_FadeMode;
extern s32 g_FadeNextMode;
extern s32 g_FadeDirection;
extern s32 g_FadeScreenMask;

extern void QuickPlayMenu_RenderFrame(QuickPlayMenuScene *s);
extern void Gfx_LoadSubBg0Scr(const void *src, u32 off, u32 size);
extern void Gfx_ResetDisplayMode(s32 a);
extern void Fade_SetBlank(s32 a);
extern void *AppHeap_AllocObj(u32 sz);
extern void *Audio_PlaySfx(int argument);
extern void *Audio_PlaySeq(int argument);
extern const s8 *Locale_FormatAssetPath(const char *format, int a);
extern void FileLoader_LoadWithCallback(const s8 *input, void (*callback)(const void *, u32, u32), u32 offset, void *argument, u32 count);
extern void *DocDialog_Create(void *p, s32 a1, s32 a2, s32 a3, s32 b1, s32 b2, s32 b3, s32 c1, s32 c2);

static inline void set_bg_layers(volatile u32 *reg, u32 layers) {
    u32 tmp = *reg & ~0x1f00;
    if (layers) {
        tmp |= layers;
    }
    *reg = tmp;
}

static inline void set_pos41(QuickPlayMenuScene *s, s32 x, s32 y) {
    s->renderX = x;
    s->renderY = y;
}

void QuickPlayMenu_InitScene(QuickPlayMenuScene *s) {
    void *p;
    Pal1 pal;
    Fade_SetBlank(0);
    Gfx_ResetDisplayMode(3);
    REG_DISPCNT &= ~0x1f00;
    REG_DISPCNT_SUB &= ~0x1f00;
    REG_DISPCNT &= 0xffcfffef;
    REG_DISPCNT_SUB &= 0xffcfffef;
    s->state = 0;
    s->timer = 0;
    s->field_6bc = 0;
    s->field_6c0 = 0;
    s->field_6c4 = -1;
    s->field_6b0 = 0;
    s->field_6c8 = 0;
    s->backPressed = 0;
    s->field_6d0 = 0;
    s->slideOffset = 0;
    g_PlayMode = PLAY_MODE_NONE;
    p = AppHeap_AllocObj(0x860);
    if (p != 0) {
        p = DocDialog_Create(p, g_AppMode, 0xe2, 3, 5, 1, 0, 1, 0);
    }
    s->docDialog = (DocDialog *)p;
    DocDialog_Init(s->docDialog);
    FileLoader_LoadWithCallback(data_020cb230, GXS_LoadBG0Char, 0, 0, 0);
    FileLoader_LoadWithCallback(Locale_FormatAssetPath(data_020cb258, -1), GXS_LoadBG0Char, 0, 0, 0);
    FileLoader_LoadWithCallback(data_020cb280, Gfx_LoadSubBg0Scr, 0, 0, 0);
    FileLoader_LoadWithCallback(data_020cb2ac, GXS_LoadBGPltt, 0, 0, 0);
    pal = data_020c64f8;
    GXS_LoadBGPltt(&pal, 0, 2);
    FileLoader_LoadWithCallback(Locale_FormatAssetPath(data_020cb2d0, -1), GXS_LoadOBJ, 0, 0, 0x5800);
    FileLoader_LoadWithCallback(Locale_FormatAssetPath(data_020cb2f8, -1), GXS_LoadOBJ, 0, (void *)0x7000, 0x1000);
    FileLoader_LoadWithCallback(data_020cb318, GXS_LoadOBJPltt, 0, 0, 0);
    SpriteGroup_Init(s);
    SpriteGroup_LoadSlot(s, 1, 0, data_020cb33c, data_020cb360);
    SpriteGroup_LoadSlot(s, 1, 1, data_020cb384, data_020cb3a0);
    SpriteGroup_SetSlotCharOffset(s, 1, 1, 0x380);
    TouchBtnMgr_Reset(s->btnMgr);
    TouchBtnMgr_AddButton(s->btnMgr, 0, 0, 0xe0, 8, 0x20, 0x40);
    TouchBtnMgr_AddButton(s->btnMgr, 1, 0, 0x78, 8, 0x5c, 0xb0);
    TouchBtnMgr_AddButton(s->btnMgr, 2, 0, 0x10, 8, 0x5c, 0xb0);
    TouchBtnMgr_AddButton(s->btnMgr, 3, 0, 0xe0, 0x80, 0x20, 0x40);
    s->btnKeyMask = 0xcf3;
    s->btnKeyId = 3;
    if (NNS_SndPlayerCountPlayingSeqBySeqNo(2) == 0) {
        Audio_PlaySeq(2);
    }
    set_bg_layers(&REG_DISPCNT, 0x1f00);
    set_bg_layers(&REG_DISPCNT_SUB, 0x1100);
}

void QuickPlayMenu_Update(QuickPlayMenuScene *s) {
    int btn;
    s->btnKeyEnabled = (s->docDialog->textState == 1);
    btn = TouchBtnMgr_Update(s->btnMgr);
    DocDialog_Update(s->docDialog);
    if (s->field_6d0 > 0) {
        s->field_6d0--;
    }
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
            switch (g_FadeMode == 0) {
            default:
                s->state++;
                s->timer = -1;
                s->field_6bc = 0;
                s->field_6c0 = 0;
                break;
            case 0:
                break;
            }
        }
        break;
    case 1:
        if (!TouchBtnMgr_IsHeld(s->btnMgr)) {
            s->backPressed = 0;
        }
        if (TouchBtnMgr_IsTriggered(s->btnMgr)) {
            switch (btn) {
            case 0:
                s->backPressed = 1;
                Audio_PlaySfx(0);
                s->field_6c8 = 0x18;
                break;
            case 1:
                g_PlayMode = PLAY_MODE_GRAPH_ALL;
                g_LastGameSceneId = SCENE_NONE;
                s->field_6c8 = 0x32;
                Audio_PlaySeq(0x11);
                break;
            case 2:
                g_PlayMode = PLAY_MODE_GRAPH_TRAINING;
                g_LastGameSceneId = SCENE_NONE;
                s->field_6c8 = 0x32;
                Audio_PlaySeq(0x11);
                break;
            case 3:
                switch (s->docDialog->textState == 1) {
                default:
                    s->field_6d0 = 20;
                    Audio_PlaySfx(0x13);
                    DocDialog_AdvancePage(s->docDialog);
                    break;
                case 0:
                    break;
                }
                break;
            }
            if (s->field_6c8 != 0) {
                s->state++;
                s->timer = -1;
                s->field_6bc = 0;
                s->field_6c0 = 0;
            }
        }
        break;
    case 2:
        s->slideOffset += 0x8000;
        if (s->timer > 15) {
            s->state++;
            s->timer = -1;
            s->field_6bc = 0;
            s->field_6c0 = 0;
        }
        break;
    case 3:
        s->slideOffset += 0x8000;
        if (s->timer == 0) {
            if (g_FadeMode == 0) {
                g_FadeMode = 3;
                g_FadeDirection = 0;
                g_FadeScreenMask = 3;
                g_FadeDuration = 0x10;
                g_FadeTimer = 0;
            }
        } else {
            switch (g_FadeMode == 0) {
            default:
                g_NextSceneId = s->field_6c8;
                break;
            case 0:
                break;
            }
        }
        break;
    }
    QuickPlayMenu_RenderFrame(s);
    s->timer++;
}

void QuickPlayMenu_RenderFrame(QuickPlayMenuScene *s) {
    SpriteGroup_SelectSprite(s, 1, 1, s->backPressed);
    s->renderX = 0x100000;
    s->renderY = 0;
    SpriteGroup_SubmitSprite(s);
    SpriteGroup_SelectSprite(s, 1, 1, ((u32)(s->docDialog->textState == 4)) ? 11 : ((s->field_6d0 > 0) ? 5 : 4));
    s->renderX = 0x100000;
    s->renderY = 0xc0000;
    s->renderAnimFlag = 1;
    NNS_G2dSetCellAnimationCurrentFrame(s->renderInst, 0x1000);
    SpriteGroup_SubmitSprite(s);
    switch (g_PlayMode) {
    case PLAY_MODE_GRAPH_ALL:
        SpriteGroup_SelectSprite(s, 1, 0, 0x17);
        s->renderX = 0xd4000;
        s->renderY = 0x60000;
        s->renderAnimFlag = 1;
        NNS_G2dSetCellAnimationCurrentFrame(s->renderInst, 0x1000);
        SpriteGroup_SubmitSprite(s);
        if (s->slideOffset < 0xb0000) {
            SpriteGroup_SelectSprite(s, 1, 0, 0x19);
            set_pos41(s, 0x6c000, s->slideOffset + 0x60000);
            SpriteGroup_SubmitSprite(s);
        }
        if (s->slideOffset < 0x70000) {
            SpriteGroup_SelectSprite(s, 1, 0, 0x1a);
            set_pos41(s, 0x6c000, s->slideOffset + 0x60000);
            SpriteGroup_SubmitSprite(s);
        }
        if (s->slideOffset < 0x30000) {
            SpriteGroup_SelectSprite(s, 1, 0, 0x1b);
            set_pos41(s, 0x6c000, s->slideOffset + 0x60000);
            SpriteGroup_SubmitSprite(s);
        }
        break;
    case PLAY_MODE_GRAPH_TRAINING:
        SpriteGroup_SelectSprite(s, 1, 0, 0x1c);
        s->renderX = 0x6c000;
        s->renderY = 0x60000;
        s->renderAnimFlag = 1;
        NNS_G2dSetCellAnimationCurrentFrame(s->renderInst, 0x1000);
        SpriteGroup_SubmitSprite(s);
        if (s->slideOffset < 0xb0000) {
            SpriteGroup_SelectSprite(s, 1, 0, 0x14);
            set_pos41(s, 0xd4000, s->slideOffset + 0x60000);
            SpriteGroup_SubmitSprite(s);
        }
        if (s->slideOffset < 0x70000) {
            SpriteGroup_SelectSprite(s, 1, 0, 0x15);
            set_pos41(s, 0xd4000, s->slideOffset + 0x60000);
            SpriteGroup_SubmitSprite(s);
        }
        if (s->slideOffset < 0x30000) {
            SpriteGroup_SelectSprite(s, 1, 0, 0x16);
            set_pos41(s, 0xd4000, s->slideOffset + 0x60000);
            SpriteGroup_SubmitSprite(s);
        }
        break;
    default:
        SpriteGroup_SelectSprite(s, 1, 0, 0x17);
        s->renderX = 0xd4000;
        s->renderY = 0x60000;
        SpriteGroup_SubmitSprite(s);
        SpriteGroup_SelectSprite(s, 1, 0, 0x1c);
        s->renderX = 0x6c000;
        s->renderY = 0x60000;
        SpriteGroup_SubmitSprite(s);
        break;
    }
    SpriteGroup_FlushPanel(s, 1);
}