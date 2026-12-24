#include "game/scene_ids.h"
#include "sdk/nitro.h"
#include "game/drawing_quiz.h"
#include "game/engine.h"
#include "game/ui_framework.h"
#include "game/menus.h"
typedef unsigned char u8;
typedef unsigned short u16;
typedef unsigned int u32;
typedef int s32;

typedef struct {
    u8 pad0[0x1a];
    u8 f1a;
} User71E8;

typedef struct {
    u8 pad0[7];
    u8 f07;
} User71F8;


extern u32 data_020d18b8;
extern u32 data_020d18d4;
extern u32 data_020d18f4;
extern u32 data_020d1910;
extern u32 data_020d192c;
extern u32 data_020d194c;
extern u32 data_020d196c;
extern u32 data_020d1988;
extern u32 data_020d19a4;
extern u32 data_020d19c4;
extern u32 data_020d19e0;
extern u32 data_020d1a18;
extern u32 data_020d19fc;
extern u32 data_020d1a50;
extern u32 data_020d1a34;
extern User71E8 **g_ProfileMetaSaves[4];
extern User71F8 **g_ProfileHeaderSaves[4];
extern u32 data_020d1a6c;
extern u32 data_020d1a88;
extern u32 data_020d1aa4;
extern u32 data_020d1ac0;

extern void DrawingGallery_LayoutTwoPlayers(DrawingGalleryScene *s);
extern void DrawingGallery_LayoutThreePlayers(DrawingGalleryScene *s);
extern void DrawingGallery_LayoutFourPlayers(DrawingGalleryScene *s);

void DrawingGallery_InitScene(DrawingGalleryScene *s, s32 a1) {
    u8 grp;
    s32 i;
    u16 pal;

    Gfx_ResetDisplayMode(3);
    REG_DISPCNT_SUB &= 0xffcfffefU;
    Fade_SetBlank(0);

    MenuBg_LoadHeaderBelt((void *)Gfx_LoadSubBg1Scr, 0, (void *)GXS_LoadBG1Char, 0, 0, 1, (void *)GXS_LoadBGPltt, g_AppMode, 0);
    FileLoader_LoadWithCallback(&data_020d18b8, (void *)GX_LoadOBJ, 0, 0, 0);
    FileLoader_LoadWithCallback(Locale_FormatAssetPath(&data_020d18d4, -1), (void *)GX_LoadOBJ, 0, 0x5000, 0);
    FileLoader_LoadWithCallback(&data_020d18f4, (void *)GX_LoadOBJPltt, 0, 0, 0);
    FileLoader_LoadWithCallback(&data_020d1910, (void *)GX_LoadBG1Char, 0, 0, 0);
    FileLoader_LoadWithCallback(Locale_FormatAssetPath(&data_020d192c, -1), (void *)GX_LoadBG1Char, 0, 0x5000, 0);
    FileLoader_LoadWithCallback(&data_020d194c, (void *)Gfx_LoadMainBg1Scr, 0, 0, 0);
    FileLoader_LoadWithCallback(&data_020d196c, (void *)GX_LoadBGPltt, 0, 0, 0);
    FileLoader_LoadWithCallback(&data_020d1988, (void *)GXS_LoadOBJ, 0, 0, 0);
    FileLoader_LoadWithCallback(Locale_FormatAssetPath(&data_020d19a4, -1), (void *)GXS_LoadOBJ, 0, 0x5000, 0);
    FileLoader_LoadWithCallback(&data_020d19c4, (void *)GXS_LoadOBJPltt, 0, 0, 0);
    FileLoader_LoadWithCallback(&data_020d19e0, (void *)GXS_LoadBGPltt, 0, 0, 0);

    SpriteGroup_Init(s);
    SpriteGroup_LoadSlot(s, 0, 0, &data_020d19fc, &data_020d1a18);
    SpriteGroup_LoadSlot(s, 1, 0, &data_020d1a34, &data_020d1a50);

    s->state = 0;
    s->subTimer = 0;
    s->field_6bc = 0;
    s->field_6c0 = 0;
    s->selBtn = -1;
    s->field_6b0 = 0;
    s->field_6d4 = a1;
    s->field_6e8 = 0;
    s->field_6ec = 0;

    grp = (*g_ProfileMetaSaves[s->slotIdx])->f1a;
    s->layout = 0;
    for (i = 0; i < 4; i++) {
        s->enabled[i] = 0;
        if ((*g_ProfileHeaderSaves[i])->f07 != 0) {
            if (grp == (*g_ProfileMetaSaves[i])->f1a) {
                s->enabled[i] = 1;
                s->layout++;
            }
        }
    }

    TouchBtnMgr_Reset(s->btnMgr);
    TouchBtnMgr_AddButton(s->btnMgr, 0, 0, 0xe0, 0x80, 0x20, 0x40);

    pal = 0x7fff;
    GX_LoadBGPltt(&pal, 0, 2);
    GXS_LoadBGPltt(&pal, 0, 2);

    if (g_PlayMode == PLAY_MODE_SUDOKU) {
        FileLoader_LoadWithCallback(&data_020d1a6c, (void *)GX_LoadBGPltt, 0x100, 0x180, 0x20);
        FileLoader_LoadWithCallback(&data_020d1a88, (void *)GXS_LoadBGPltt, 0x100, 0x180, 0x20);
        FileLoader_LoadWithCallback(&data_020d1aa4, (void *)GX_LoadOBJPltt, 0x100, 0x180, 0x20);
        FileLoader_LoadWithCallback(&data_020d1ac0, (void *)GXS_LoadOBJPltt, 0x100, 0x180, 0x20);
    }

    MI_DmaFill32(GXi_DmaId, G2_GetBG0CharPtr(), 0, 0x8000);
    MI_DmaFill32(GXi_DmaId, G2S_GetBG0CharPtr(), 0, 0x8000);

    if (s->layout == 2) {
        DrawingGallery_LayoutTwoPlayers(s);
        REG_DISPCNT = (REG_DISPCNT & ~0x1f00U) | 0x1300U;
        REG_DISPCNT_SUB = (REG_DISPCNT_SUB & ~0x1f00U) | 0x1300U;
    } else if (s->layout == 3) {
        DrawingGallery_LayoutThreePlayers(s);
        REG_DISPCNT = (REG_DISPCNT & ~0x1f00U) | 0x1200U;
        REG_DISPCNT_SUB = (REG_DISPCNT_SUB & ~0x1f00U) | 0x1200U;
    } else {
        DrawingGallery_LayoutFourPlayers(s);
        REG_DISPCNT = (REG_DISPCNT & ~0x1f00U) | 0x1200U;
        REG_DISPCNT_SUB = (REG_DISPCNT_SUB & ~0x1f00U) | 0x1200U;
    }

    if (g_CurSceneId == SCENE_DRAWING_GALLERY) {
        Audio_PlaySeq(7);
    }
}