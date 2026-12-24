#include "game/scene_ids.h"
#include "sdk/nitro.h"
#include "game/engine.h"
#include "game/ui_framework.h"
typedef unsigned char u8;
typedef unsigned short u16;
typedef unsigned int u32;
typedef int s32;
typedef volatile u16 vu16;
typedef volatile u32 vu32;

typedef struct {
    u8 pad0[0x250];
    void *obj_250;
    s32 pad254;
    s32 pos_x;
    s32 pos_y;
    u8 pad260[8];
    s32 field_268;
    u8 pad26c[0x24];
    u8 sub_290[0x420];
    s32 f6b0;
    s32 state_6b4;
    s32 frame_6b8;
    s32 f6bc;
    s32 f6c0;
    s32 sel_6c4;
    s32 pad6c8;
    s32 f6cc;
    s32 f6d0;
    s32 flag_6d4;
} Obj3CFC0;

extern u32 data_020d1720;
extern u32 data_020d173c;
extern u32 data_020d1758;
extern u32 data_020d1788;
extern u32 data_020d17b8;
extern u32 data_020d17d4;
extern u32 data_020d17f0;
extern u32 data_020d180c;
extern u32 data_020d1828;
extern u32 data_020d1854;
extern u32 data_020d1880;
extern u32 data_020d189c;

extern void CountdownScene_RenderSprites(void *h);

static inline void next_state(Obj3CFC0 *s) {
    s->state_6b4++;
    s->frame_6b8 = -1;
    s->f6bc = 0;
    s->f6c0 = 0;
}

Obj3CFC0 *CountdownScene_Destroy(Obj3CFC0 *s) {
    SpriteGroup_UnloadSlot(s, 0, 0);
    SpriteGroup_UnloadSlot(s, 0, 1);
    SpriteGroup_UnloadSlot(s, 1, 0);
    TouchBtnMgr_Destroy(s->sub_290);
    SpriteGroup_Destroy(s);
    return s;
}

void CountdownScene_InitScene(Obj3CFC0 *s) {
    Fade_SetBlank(0);
    Gfx_ResetDisplayMode(3);
    FileLoader_LoadWithCallback(&data_020d1720, GX_LoadOBJ, 0, 0, 0);
    FileLoader_LoadWithCallback(&data_020d173c, GX_LoadOBJPltt, 0, 0, 0);
    FileLoader_LoadWithCallback(&data_020d1758, GX_LoadOBJ, 0, 0x6c00, 0x1400);
    FileLoader_LoadWithCallback(&data_020d1788, GX_LoadOBJPltt, 0x40, 0x40, 0x20);
    FileLoader_LoadWithCallback(&data_020d17b8, GXS_LoadOBJ, 0, 0, 0);
    FileLoader_LoadWithCallback(&data_020d17d4, GXS_LoadOBJPltt, 0, 0, 0);
    SpriteGroup_Init(s);
    SpriteGroup_LoadSlot(s, 0, 0, &data_020d17f0, &data_020d180c);
    SpriteGroup_LoadSlot(s, 0, 1, &data_020d1828, &data_020d1854);
    SpriteGroup_SetSlotCharOffset(s, 0, 1, 0x360);
    SpriteGroup_LoadSlot(s, 1, 0, &data_020d1880, &data_020d189c);
    HW_BG_PLTT_VU16[0] = 0x7fff;
    HW_DB_BG_PLTT_VU16[0] = 0x7fff;
    s->state_6b4 = 0;
    s->frame_6b8 = 0;
    s->f6bc = 0;
    s->f6c0 = 0;
    s->sel_6c4 = -1;
    s->f6b0 = 0;
    s->f6cc = 0;
    s->f6d0 = g_LastGameSceneId;
    REG_DISPCNT = (REG_DISPCNT & ~0x1f00u) | 0x1000u;
    REG_DISPCNT_SUB = (REG_DISPCNT_SUB & ~0x1f00u) | 0x1000u;
}

void CountdownScene_Update(Obj3CFC0 *s) {
    CountdownScene_RenderSprites(s);
    switch (s->state_6b4) {
    case 0:
        if (s->frame_6b8 == 0) {
            if (g_FadeMode == 0) {
                g_FadeMode = 2;
                g_FadeDirection = 1;
                g_FadeScreenMask = 3;
                g_FadeDuration = 1;
                g_FadeTimer = 0;
            }
        } else {
            switch (g_FadeMode == 0) {
            default:
                next_state(s);
                break;
            case 0:
                break;
            }
        }
        break;
    case 1:
        if (g_PadTriggered & 8) {
            s32 ok = 1;
            switch (g_PlayMode) {
            case PLAY_MODE_TRAINING:
                s->f6d0 = 0x32;
                break;
            case PLAY_MODE_QUICK_STROOP:
            case PLAY_MODE_QUICK_CALC:
            case PLAY_MODE_QUICK_SUDOKU:
                s->f6d0 = 4;
                break;
            case PLAY_MODE_SUDOKU:
                s->f6d0 = 0x7d;
                break;
            default:
                ok = 0;
                break;
            }
            if (ok) {
                if (g_FadeMode == 0) {
                    g_FadeMode = 2;
                    g_FadeDirection = 0;
                    g_FadeScreenMask = 3;
                    g_FadeDuration = 1;
                    g_FadeTimer = 0;
                }
                next_state(s);
                break;
            }
        }
        if (s->frame_6b8 == 180) {
            if (g_FadeMode == 0) {
                g_FadeMode = 2;
                g_FadeDirection = 0;
                g_FadeScreenMask = 3;
                g_FadeDuration = 1;
                g_FadeTimer = 0;
            }
            next_state(s);
        }
        if (s->f6cc % 60 == 0) {
            if (s->f6cc / 60 < 3) {
                Audio_PlaySfx(0xf);
            } else {
                Audio_PlaySfx(0x10);
            }
        }
        s->f6cc++;
        break;
    case 2:
        switch (g_FadeMode == 0) {
        default:
            g_NextSceneId = s->f6d0;
            break;
        case 0:
            break;
        }
        break;
    }
    s->frame_6b8++;
}