#include "game/engine.h"
#include "game/ui_framework.h"
#include "game/doc_dialog.h"
typedef unsigned char u8;
typedef unsigned short u16;
typedef unsigned int u32;
typedef int s32;

typedef struct {
    u8 pad0[0x24c];
    u8 f24c;
} GlobalObj;

typedef struct {
    u8 pad0[0x290];
    u8 btn_290[0x424];
    s32 state_6b4;
    s32 timer_6b8;
    s32 pad6bc[3];
    s32 next_scene_6c8;
    s32 sel_6cc;
    u8 flag_6d0;
    u8 pad6d1[3];
    void *obj_6d4;
    u8 f6d8;
} Scene49;

extern GlobalObj *g_SudokuPuzzleList;

extern void SudokuPuzzleList_LoadDifficulty(GlobalObj *g, s32 idx);
extern void SudokuPuzzleList_AllocGlobal(void);
extern void SudokuMenu_RenderFrame(Scene49 *s);

void SudokuMenu_Update(Scene49 *s) {
    DocDialog_Update(s->obj_6d4);
    SudokuMenu_RenderFrame(s);
    switch (s->state_6b4) {
    case 0:
        if (s->timer_6b8 == 0) {
            if (g_FadeMode == 0) {
                g_FadeMode = g_FadeNextMode;
                g_FadeDirection = 1;
                g_FadeScreenMask = 3;
                g_FadeDuration = 0x10;
                g_FadeTimer = 0;
            }
        } else {
            if ((g_FadeMode ? 0 : 1) != 0) {
                s->state_6b4 = 1;
                s->timer_6b8 = -1;
            }
        }
        break;
    case 1:
        {
            s32 touch = TouchBtnMgr_Update(s->btn_290);
            if (TouchBtnMgr_IsTriggered(s->btn_290) != 0) {
                switch (touch) {
                case 0:
                    s->next_scene_6c8 = 0x19;
                    s->f6d8 = 1;
                    Audio_PlaySfx(0);
                    break;
                case 1:
                    Audio_PlaySeq(0x10);
                    s->next_scene_6c8 = 0x85;
                    break;
                case 2:
                case 3:
                case 4:
                case 5:
                case 6:
                case 7:
                    {
                        GlobalObj *g;
                        SudokuPuzzleList_AllocGlobal();
                        g = g_SudokuPuzzleList;
                        Audio_PlaySeq(0x10);
                        switch (touch) {
                        case 2:
                            s->next_scene_6c8 = 0x7d;
                            SudokuPuzzleList_LoadDifficulty(g, 1);
                            break;
                        case 3:
                            s->next_scene_6c8 = 0x7d;
                            SudokuPuzzleList_LoadDifficulty(g, 2);
                            break;
                        case 4:
                            s->next_scene_6c8 = 0x7d;
                            SudokuPuzzleList_LoadDifficulty(g, 3);
                            break;
                        case 5:
                            s->next_scene_6c8 = 0x86;
                            SudokuPuzzleList_LoadDifficulty(g, 1);
                            break;
                        case 6:
                            s->next_scene_6c8 = 0x87;
                            SudokuPuzzleList_LoadDifficulty(g, 2);
                            break;
                        case 7:
                            s->next_scene_6c8 = 0x88;
                            SudokuPuzzleList_LoadDifficulty(g, 3);
                            break;
                        }
                        g->f24c = 0;
                    }
                    break;
                }
                s->sel_6cc = touch;
                if (s->next_scene_6c8 != 0) {
                    s->state_6b4 = 2;
                    s->timer_6b8 = -1;
                }
            }
        }
        break;
    case 2:
        if (s->timer_6b8 > 15) {
            s->state_6b4 = 3;
            s->timer_6b8 = -1;
        }
        break;
    case 3:
        if (s->timer_6b8 == 0) {
            if (g_FadeMode == 0) {
                g_FadeMode = 3;
                g_FadeDirection = 0;
                g_FadeScreenMask = 3;
                g_FadeDuration = 0x10;
                g_FadeTimer = 0;
            }
        } else {
            if ((g_FadeMode ? 0 : 1) != 0) {
                g_NextSceneId = s->next_scene_6c8;
            }
        }
        break;
    }
    SpriteGroup_FlushPanel(s, 1);
    s->timer_6b8++;
}
