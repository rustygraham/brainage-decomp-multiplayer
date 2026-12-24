#include "game/engine.h"
#include "game/ui_framework.h"
#include "game/doc_dialog.h"
typedef unsigned char u8;
typedef unsigned short u16;
typedef unsigned int u32;
typedef int s32;

typedef struct {
    s32 v[3];
} S32Arr3;

typedef struct {
    u8 pad0[0x258];
    s32 pos_x;
    s32 pos_y;
    u8 pad260[0x30];
    u8 btn_290[0x424];
    s32 state_6b4;
    s32 timer_6b8;
    s32 f6bc;
    s32 f6c0;
    s32 pad6c4;
    s32 next_scene_6c8;
    s32 pad6cc;
    s32 pad6d0;
    u8 sub_6d4[0xf8];
    u8 sel_7cc[3];
    u8 page_7cf;
    s32 count_7d0;
    u8 back_7d4;
    u8 pad7d5[3];
    void *obj_7d8;
} Scene42;

extern const S32Arr3 data_020c64fc;

extern void ScoreBoard_LoadSignatureSprites(void *s, s32 page);
extern void ScoreBoard_LoadScoreDigitSprites(void *s, s32 page);
extern s32 ScoreBoard_GetPageFormatIds(void *s, s32 idx, s32 *out);

void RankingScene_RenderFrame(Scene42 *s);

void RankingScene_Update(Scene42 *s) {
    s32 touch = TouchBtnMgr_Update(s->btn_290);
    DocDialog_Update(s->obj_7d8);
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
                s->state_6b4++;
                s->timer_6b8 = -1;
                s->f6bc = 0;
                s->f6c0 = 0;
            }
        }
        break;
    case 1:
        if (TouchBtnMgr_IsTriggered(s->btn_290) != 0) {
            switch (touch) {
            case 0:
                s->state_6b4++;
                s->timer_6b8 = -1;
                s->f6bc = 0;
                s->f6c0 = 0;
                Audio_PlaySfx(0);
                s->back_7d4 = 1;
                break;
            case 1:
                if (s->page_7cf != 0) {
                    s32 i;
                    for (i = 0; i < 3; i++) {
                        s->sel_7cc[i] = 0;
                    }
                    s->page_7cf = 0;
                    Audio_PlaySeq(0x11);
                    ScoreBoard_LoadScoreDigitSprites(s->sub_6d4, s->page_7cf);
                    ScoreBoard_LoadSignatureSprites(s->sub_6d4, s->page_7cf);
                }
                break;
            case 2:
                if (s->page_7cf == 0) {
                    s32 i;
                    for (i = 0; i < 3; i++) {
                        s->sel_7cc[i] = 0;
                    }
                    s->page_7cf = 1;
                    Audio_PlaySeq(0x11);
                    ScoreBoard_LoadScoreDigitSprites(s->sub_6d4, s->page_7cf);
                    ScoreBoard_LoadSignatureSprites(s->sub_6d4, s->page_7cf);
                }
                break;
            case 3:
            case 4:
            case 5:
                {
                    s32 idx = touch - 3;
                    if (idx < s->count_7d0) {
                        if (s->sel_7cc[idx] != 0) {
                            s->sel_7cc[idx] = 0;
                            Audio_PlaySfx(0x3d);
                        } else {
                            s->sel_7cc[idx] = 1;
                            Audio_PlaySfx(0x1c);
                        }
                    }
                }
                break;
            }
        }
        break;
    case 2:
        if (s->timer_6b8 > 15) {
            s->state_6b4++;
            s->timer_6b8 = -1;
            s->f6bc = 0;
            s->f6c0 = 0;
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
    RankingScene_RenderFrame(s);
    s->timer_6b8++;
}

void RankingScene_RenderFrame(Scene42 *s) {
    S32Arr3 tbl;
    s32 ids[3];
    s32 b, i, x, a;

    SpriteGroup_SelectSprite(s, 1, 0, s->back_7d4 ? 0x90 : 0x8f);
    s->pos_x = 0x100000;
    s->pos_y = 0;
    SpriteGroup_SubmitSprite(s);

    SpriteGroup_SelectSprite(s, 1, 0, s->page_7cf ? 0x92 : 0x91);
    s->pos_x = 0x100000;
    s->pos_y = 0x58000;
    SpriteGroup_SubmitSprite(s);

    SpriteGroup_SelectSprite(s, 1, 0, s->page_7cf ? 0x93 : 0x94);
    s->pos_x = 0x100000;
    s->pos_y = 0x89000;
    SpriteGroup_SubmitSprite(s);

    if (s->page_7cf == 0) {
        SpriteGroup_SelectSprite(s, 1, 0, 0x95);
        s->pos_x = 0x80000;
        s->pos_y = 0x60000;
        SpriteGroup_SubmitSprite(s);
    }

    tbl = data_020c64fc;
    s->count_7d0 = ScoreBoard_GetPageFormatIds(s->sub_6d4, s->page_7cf, ids);
    for (i = 0; i < 3; i++) {
        switch (i) {
        case 0:
            x = 0x80000;
            break;
        case 1:
            x = 0x44000;
            break;
        case 2:
            x = 0x8000;
            break;
        }
        if (i < s->count_7d0) {
            if (s->sel_7cc[i] == 0) {
                a = ids[i];
                b = tbl.v[i];
            } else {
                a = tbl.v[i] + 0x2d - tbl.v[0];
                b = tbl.v[i] + 1 - tbl.v[0];
            }
        } else {
            switch (i) {
            case 0:
                b = 0x8a;
                break;
            case 1:
                b = 0x8b;
                break;
            case 2:
                b = 0x8c;
                break;
            }
            a = -1;
        }
        if (a >= 0) {
            SpriteGroup_SelectSprite(s, 1, 0, a);
            s->pos_x = x;
            s->pos_y = 0x60000;
            SpriteGroup_SubmitSprite(s);
        }
        if (b >= 0) {
            SpriteGroup_SelectSprite(s, 1, 0, b);
            s->pos_x = x;
            s->pos_y = 0x60000;
            SpriteGroup_SubmitSprite(s);
        }
    }
    SpriteGroup_FlushPanel(s, 1);
}
