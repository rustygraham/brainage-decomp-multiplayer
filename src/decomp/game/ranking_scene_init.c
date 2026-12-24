#include "sdk/nitro.h"
#include "game/engine.h"
#include "game/ui_framework.h"
#include "game/save_system.h"
#include "game/doc_dialog.h"
typedef unsigned char u8;
typedef signed char s8;
typedef unsigned short u16;
typedef short s16;
typedef unsigned int u32;
typedef int s32;
typedef volatile u32 vu32;

typedef struct {
    s32 a;
    s32 b;
} DlgEntry;

typedef struct {
    u8 render_00[0x290];
    u8 btn_290[0x420];
    s32 field_6b0;
    s32 field_6b4;
    s32 field_6b8;
    s32 field_6bc;
    s32 field_6c0;
    s32 field_6c4;
    s32 field_6c8;
    s32 field_6cc;
    s32 field_6d0;
    u8 tile_6d4[0xf8];
    u8 arr_7cc[3];
    u8 field_7cf;
    u8 pad_7d0[4];
    u8 field_7d4;
    u8 pad_7d5[3];
    void *dlg_7d8;
} SceneWork;

extern DlgEntry data_020c6508[];
extern const s8 data_020cb3bc[];
extern const s8 data_020cb3e0[];
extern const s8 data_020cb404[];
extern const s8 data_020cb42c[];
extern const s8 data_020cb450[];
extern const s8 data_020cb474[];
extern const s8 data_020cb498[];
extern const s8 data_020cb4bc[];
extern const s8 data_020cb4dc[];

extern s32 GameId_FromSceneId(s32 scene);
extern void ScoreBoard_Init(void *m, s32 cur_slot, s32 game_id, s32 cur_score);
extern void *DocDialog_Create(void *s, s32 a1, s32 a2, s32 a3, s32 a4, s32 a5, s32 a6, s32 a7, s32 a8);
extern s32 Locale_GetLanguage(s32 a);
extern void ScoreBoard_LoadScoreDigitSprites(void *m, s32 a);
extern void ScoreBoard_LoadSignatureSprites(void *m, s32 a);


void RankingScene_InitScene(SceneWork *w) {
    s32 i;
    void *p;

    Fade_SetBlank(0);
    Gfx_ResetDisplayMode(3);

    REG_DISPCNT &= ~0x1f00;
    REG_DISPCNT_SUB &= ~0x1f00;
    REG_DISPCNT &= ~0x00300010;
    REG_DISPCNT_SUB &= ~0x00300010;

    w->field_6b4 = 0;
    w->field_6b8 = 0;
    w->field_6bc = 0;
    w->field_6c0 = 0;
    w->field_6c4 = -1;
    w->field_6b0 = 0;
    for (i = 0; i < 3; i++) {
        w->arr_7cc[i] = 0;
    }
    w->field_7cf = 0;
    w->field_7d4 = 0;
    w->field_6c8 = 0x32;
    w->field_6cc = g_ActiveSaveSlot;
    w->field_6d0 = GameId_FromSceneId(g_LastGameSceneId);

    ScoreBoard_Init(w->tile_6d4, w->field_6cc, w->field_6d0, -1);

    p = AppHeap_AllocObj(0x860);
    if (p != 0) {
        p = DocDialog_Create(p, g_AppMode, 0xc4,
                          data_020c6508[w->field_6d0].a,
                          data_020c6508[w->field_6d0].b,
                          1, 0, 1, 0);
    }
    w->dlg_7d8 = p;
    DocDialog_Init(w->dlg_7d8);

    FileLoader_LoadWithCallback(data_020cb3bc, (void *)GXS_LoadBG0Char, 0, 0, 0);
    FileLoader_LoadWithCallback(data_020cb3e0, (void *)GXS_LoadBG0Char, (u32)(Locale_GetLanguage(-1) << 11) + 0x800, 0x800, 0x800);
    FileLoader_LoadWithCallback(data_020cb404, (void *)Gfx_LoadSubBg0Scr, 0, 0, 0);
    FileLoader_LoadWithCallback(data_020cb42c, (void *)GXS_LoadBGPltt, 0, 0, 0);
    FileLoader_LoadWithCallback(data_020cb450, (void *)GXS_LoadOBJ, 0, 0, 0);
    FileLoader_LoadWithCallback(Locale_FormatAssetPath(data_020cb474, -1), (void *)GXS_LoadOBJ, 0, 0x3000, 0x4000);
    FileLoader_LoadWithCallback(data_020cb498, (void *)GXS_LoadOBJPltt, 0, 0, 0);

    SpriteGroup_Init(w->render_00);
    SpriteGroup_LoadSlot(w->render_00, 1, 0, data_020cb4bc, data_020cb4dc);

    TouchBtnMgr_Reset(w->btn_290);
    TouchBtnMgr_AddButton(w->btn_290, 0, 0, 0xe0, 0x00, 0x20, 0x40);
    TouchBtnMgr_AddButton(w->btn_290, 2, 0, 0xe0, 0x50, 0x20, 0x38);
    TouchBtnMgr_AddButton(w->btn_290, 1, 0, 0xe0, 0x88, 0x20, 0x38);
    TouchBtnMgr_AddButton(w->btn_290, 3, 1, 0x9e, 0x60, 0x1a, 0x5c);
    TouchBtnMgr_AddButton(w->btn_290, 4, 1, 0x62, 0x60, 0x1a, 0x5c);
    TouchBtnMgr_AddButton(w->btn_290, 5, 1, 0x26, 0x60, 0x1a, 0x5c);

    ScoreBoard_LoadScoreDigitSprites(w->tile_6d4, w->field_7cf);
    ScoreBoard_LoadSignatureSprites(w->tile_6d4, w->field_7cf);

    REG_DISPCNT = (REG_DISPCNT & ~0x1f00) | 0x1700;
    REG_DISPCNT_SUB = (REG_DISPCNT_SUB & ~0x1f00) | 0x1100;
}
