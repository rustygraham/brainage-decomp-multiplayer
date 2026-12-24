#include "game/scene_ids.h"
#include "sdk/nitro.h"
#include "game/text_engine.h"
#include "game/minigame_scenes.h"
#include "game/engine.h"
#include "game/ui_framework.h"
typedef unsigned char u8;
typedef signed char s8;
typedef unsigned short u16;
typedef signed short s16;
typedef unsigned int u32;
typedef signed int s32;


extern void ReadingAloud_UploadPagesToVram(ReadingAloudScene *s);
extern void ReadingAloud_RenderSprites(ReadingAloudScene *s);
extern s32 ReadingAloud_IsPageFlippedTooFast(ReadingAloudScene *s);
extern void ReadingAloud_RecordScore(ReadingAloudScene *s, s32 frames);
extern void TextBox_Clear(TextBox *tb);
extern s32 TextBox_RenderText(TextBox *rs, s32 a1, s32 a2, s32 a3, s32 a4);
extern void *Bmg_Destroy(void *bmg);
extern TextBox *TextBox_Destroy(TextBox *s);

extern u32 data_020d1d44;
extern u32 data_020d1d5c;
extern u32 data_020d1d74;
extern u32 data_020d1d90;
extern u32 data_020d1db0;
extern u32 data_020d1dcc;
extern u32 data_020d1de8;
extern u32 data_020d1e08;
extern u32 data_020d1e40;
extern u32 data_020d1e24;
extern u32 data_020d1e78;
extern u32 data_020d1e5c;

static inline void rs_set_msg(TextBox *rs, void *msg) {
    rs->start = msg;
    rs->cursor = msg;
}

ReadingAloudScene *ReadingAloud_Destroy(ReadingAloudScene *s) {
    {
        void *p = s->bmg;
        if (p != 0) {
            if (p != 0) {
                Bmg_Destroy(p);
                AppHeap_FreeObj(p);
            }
        }
    }
    if (s->fontObj != 0) {
        AppHeap_FreeObj(s->fontObj);
    }
    if (s->fontBuf != 0) {
        AppHeap_Free(s->fontBuf);
    }
    {
        TextBox *p = s->scrollMain;
        if (p != 0) {
            if (p != 0) {
                TextBox_Destroy(p);
                AppHeap_FreeObj(p);
            }
        }
    }
    {
        TextBox *p = s->scrollSub;
        if (p != 0) {
            if (p != 0) {
                TextBox_Destroy(p);
                AppHeap_FreeObj(p);
            }
        }
    }
    {
        void *p = s->canvasMain;
        if (p != 0) {
            if (p != 0) {
                Canvas_Destroy(p);
                AppHeap_FreeObj(p);
            }
        }
    }
    {
        void *p = s->canvasSub;
        if (p != 0) {
            if (p != 0) {
                Canvas_Destroy(p);
                AppHeap_FreeObj(p);
            }
        }
    }
    SpriteGroup_UnloadSlot(s, 0, 0);
    SpriteGroup_UnloadSlot(s, 1, 0);
    TouchBtnMgr_Destroy(s->btnMgr);
    SpriteGroup_Destroy(s);
    return s;
}

void ReadingAloud_InitScene(ReadingAloudScene *s) {
    REG_DISPCNT &= ~0x1f00;
    REG_DISPCNT_SUB &= ~0x1f00;
    Fade_SetBlank(0);

    if (g_IsLeftHanded != 0) {
        REG_POWCNT1 &= ~0x8000;
    }

    FileLoader_LoadWithCallback(&data_020d1d44, (void *)GX_LoadBGPltt, 0, 0, 0);
    FileLoader_LoadWithCallback(&data_020d1d5c, (void *)GXS_LoadBGPltt, 0, 0, 0);

    HW_BG_PLTT_VU16[0] = 0x7fff;
    HW_DB_BG_PLTT_VU16[0] = 0x7fff;
    HW_BG_PLTT_VU16[0x21] = 0;
    HW_DB_BG_PLTT_VU16[0x21] = 0;

    FileLoader_LoadWithCallback(&data_020d1d74, (void *)GX_LoadOBJ, 0x4000, 0x4000, 0x2000);
    FileLoader_LoadWithCallback(Locale_FormatAssetPath(&data_020d1d90, -1), (void *)GX_LoadOBJ, 0, 0x6000, 0);
    FileLoader_LoadWithCallback(&data_020d1db0, (void *)GX_LoadOBJPltt, 0, 0, 0);
    FileLoader_LoadWithCallback(&data_020d1dcc, (void *)GXS_LoadOBJ, 0x4000, 0x4000, 0x2000);
    FileLoader_LoadWithCallback(Locale_FormatAssetPath(&data_020d1de8, -1), (void *)GXS_LoadOBJ, 0, 0x6000, 0);
    FileLoader_LoadWithCallback(&data_020d1e08, (void *)GXS_LoadOBJPltt, 0, 0, 0);

    SpriteGroup_Init(s);
    SpriteGroup_LoadSlot(s, 0, 0, &data_020d1e24, &data_020d1e40);
    SpriteGroup_LoadSlot(s, 1, 0, &data_020d1e5c, &data_020d1e78);

    REG_DISPCNT = (REG_DISPCNT & ~0x1f00) | 0x1300;
    REG_DISPCNT_SUB = (REG_DISPCNT_SUB & ~0x1f00) | 0x1300;

    TouchBtnMgr_Reset(s->btnMgr);
    TouchBtnMgr_AddButton(s->btnMgr, 0, 0, 0xe0, 8, 0x20, 0x40);
    TouchBtnMgr_AddButton(s->btnMgr, 1, 0, 0xe0, 0x80, 0x20, 0x40);

    s->state = 0;
    s->timer = 0;
    s->field_6bc = 0;
    s->field_6c0 = 0;
    s->field_6c4 = -1;
    s->field_6b0 = 0;
    s->hasEndMark = 0;
    s->btnAnimTimer = 0;
}

void ReadingAloud_Update(ReadingAloudScene *s) {
    s32 touch;

    touch = TouchBtnMgr_Update(s->btnMgr);
    ReadingAloud_RenderSprites(s);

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
            case 0:
                break;
            default:
                s->state++;
                s->timer = -1;
                s->field_6bc = 0;
                s->field_6c0 = 0;
                break;
            }
        }
        break;
    case 1:
        switch (s->field_6bc) {
        case 0:
            if (TouchBtnMgr_IsTriggered(s->btnMgr) != 0 || g_PadTriggered != 0) {
                if (touch == 1 || (g_PadTriggered & 0x480) != 0) {
                    s->field_6c4 = 1;
                    s->btnAnimTimer = 0x14;
                    s->field_6bc = 1;
                } else if (touch == 0 || (g_PadTriggered & 0x42) != 0) {
                    if (s->curPage > 0) {
                        s->field_6c4 = 0;
                        s->btnAnimTimer = 0x14;
                        s->field_6bc = 2;
                    }
                }
            }
            break;
        case 1:
            if (ReadingAloud_IsPageFlippedTooFast(s) != 0) {
                Audio_PlaySfx(8);
                if (g_FadeMode == 0) {
                    g_FadeMode = 3;
                    g_FadeDirection = 0;
                    g_FadeScreenMask = 3;
                    g_FadeDuration = 0x10;
                    g_FadeTimer = 0;
                }
                s->field_6c8 = 0x6a;
                s->btnAnimTimer = 10000;
                s->state = 3;
                s->timer = -1;
                if (s->hasBgm != 0) {
                    Audio_StopBgm(0x28);
                }
            } else if (s->curPage == s->lastPage) {
                ReadingAloud_RecordScore(s, s->timer);
                s->btnAnimTimer = 10000;
                s->state++;
                s->timer = -1;
                s->field_6bc = 0;
                s->field_6c0 = 0;
                if (s->hasBgm != 0) {
                    Audio_StopBgm(0x14);
                }
            } else {
                s32 eof = 0;
                void *next;
                Audio_PlaySfx(8);
                next = (void *)s->scrollSub->cursor;
                s->curPage++;
                s->pages[s->curPage] = next;
                if (s->hasBgm != 0) {
                    REG_DISPCNT = (REG_DISPCNT & ~0x1f00) | 0x1000;
                    REG_DISPCNT_SUB = (REG_DISPCNT_SUB & ~0x1f00) | 0x1000;
                }
                rs_set_msg(s->scrollMain, s->pages[s->curPage]);
                TextBox_Clear(s->scrollMain);
                ReadingAloud_UploadPagesToVram(s);
                if (TextBox_RenderText(s->scrollMain, -1, 1, s->hasBgm, 1) == 2) {
                    eof = 1;
                    s->lastPage = s->curPage;
                    s->hasEndMark = 1;
                }
                TextBox_Clear(s->scrollSub);
                ReadingAloud_UploadPagesToVram(s);
                if (eof == 0) {
                    rs_set_msg(s->scrollSub, (void *)s->scrollMain->cursor);
                    TextBox_Clear(s->scrollSub);
                    if (TextBox_RenderText(s->scrollSub, -1, 1, s->hasBgm, 1) == 2) {
                        s->lastPage = s->curPage;
                    }
                }
                if (s->hasBgm != 0) {
                    REG_DISPCNT = (REG_DISPCNT & ~0x1f00) | 0x1300;
                    REG_DISPCNT_SUB = (REG_DISPCNT_SUB & ~0x1f00) | 0x1300;
                }
                s->pageChars[s->curPage] = s->scrollMain->charCount + s->scrollSub->charCount;
                s->field_6bc = 0;
            }
            break;
        case 2:
            Audio_PlaySfx(0xc);
            if (s->hasBgm != 0) {
                REG_DISPCNT = (REG_DISPCNT & ~0x1f00) | 0x1000;
                REG_DISPCNT_SUB = (REG_DISPCNT_SUB & ~0x1f00) | 0x1000;
            }
            s->curPage--;
            rs_set_msg(s->scrollMain, s->pages[s->curPage]);
            TextBox_Clear(s->scrollMain);
            ReadingAloud_UploadPagesToVram(s);
            TextBox_RenderText(s->scrollMain, -1, 1, s->hasBgm, 1);
            rs_set_msg(s->scrollSub, (void *)s->scrollMain->cursor);
            TextBox_Clear(s->scrollSub);
            ReadingAloud_UploadPagesToVram(s);
            TextBox_RenderText(s->scrollSub, -1, 1, s->hasBgm, 1);
            if (s->hasBgm != 0) {
                REG_DISPCNT = (REG_DISPCNT & ~0x1f00) | 0x1300;
                REG_DISPCNT_SUB = (REG_DISPCNT_SUB & ~0x1f00) | 0x1300;
            }
            s->field_6bc = 0;
            break;
        }
        break;
    case 2:
        if (s->timer == 0) {
            Audio_PlaySeq(8);
        } else if (s->timer >= 0x6e) {
            if (g_FadeMode == 0) {
                g_FadeMode = 3;
                g_FadeDirection = 0;
                g_FadeScreenMask = 3;
                g_FadeDuration = 0x10;
                g_FadeTimer = 0;
            }
            s->field_6c8 = 0x2b;
            s->state++;
            s->timer = -1;
            s->field_6bc = 0;
            s->field_6c0 = 0;
        }
        break;
    case 3:
        switch (g_FadeMode == 0) {
        case 0:
            break;
        default:
            if (s->isCredits != 0) {
                g_NextSceneId = 0x75;
            } else if (g_CurSceneId == SCENE_READING_ALOUD_ALT) {
                g_NextSceneId = SCENE_LOGO_COPYRIGHT;
            } else {
                g_NextSceneId = s->field_6c8;
            }
            break;
        }
        break;
    }

    if ((g_PadTriggered & 8) != 0) {
        if (g_FadeMode == 0) {
            g_FadeMode = 3;
            g_FadeDirection = 0;
            g_FadeScreenMask = 3;
            g_FadeDuration = 0x10;
            g_FadeTimer = 0;
        }
        s->field_6c8 = 0x32;
        s->state = 3;
        s->timer = -1;
        if (s->hasBgm != 0) {
            Audio_StopBgm(0x28);
        }
    }

    if (s->btnAnimTimer == 0) {
        s->field_6c4 = -1;
    }
    s->btnAnimTimer = Math_MaxInt(s->btnAnimTimer - 1, 0);
    s->pageFrames[s->curPage]++;
    s->timer++;
}