#include "game/scene_ids.h"
#include "sdk/nitro.h"
#include "game/doc_dialog.h"
#include "game/save_system.h"
#include "game/menu_scenes.h"
#include "game/ui_framework.h"
#include "game/engine.h"
#include "game/menus.h"
typedef signed char s8;
typedef unsigned char u8;
typedef signed short s16;
typedef unsigned short u16;
typedef signed int s32;
typedef unsigned int u32;


typedef void (*LoaderCb)(const void *, u32, u32);

extern void InterviewScene_RenderSprites(InterviewScene *s);
extern void InterviewScene_SaveAnswer(InterviewScene *s);
extern void Gfx_SetSubBg0Offset(int x, int y);
extern DocDialog *DocDialog_Create(DocDialog *s, s32 a1, s32 a2, s32 a3, s32 a4, s32 a5, s32 a6, s32 a7, s32 a8);
extern u32 SaveSystem_AddDaysToDate(int year, int month, int day, int delta);
extern void DocDialog_SetIntArg(DocDialog *s, s32 idx, s32 val, s32 pad);
extern void Gfx_SetMainBg3Offset(int x, int y);
extern void Gfx_LoadMainBg3Scr(const void *src, u32 off, u32 size);
extern ProfileMetaSave *InterviewSave_Create(ProfileMetaSave *w);
extern int InterviewSave_Load(ProfileMetaSave *m, int slot);
extern ProfileMetaSave *InterviewSave_Destroy(ProfileMetaSave *w);

extern ProfileMetaBlock **g_SudokuSuspendSave;
extern ProfileMetaBlock **g_ProfileMetaSaves[];
extern s32 g_AppMode;

extern const char data_020d1adc[];
extern const char data_020d1af8[];
extern const char data_020d1b1c[];
extern const char data_020d1b40[];
extern const char data_020d1b5c[];
extern const char data_020d1b7c[];
extern const char data_020d1b98[];
extern const char data_020d1bb4[];
extern const char data_020d1bd4[];
extern const char data_020d1bf4[];
extern const char data_020d1c10[];
extern const char data_020d1c2c[];
extern const char data_020d1c48[];
extern const char data_020d1c64[];
extern const char data_020d1c80[];
extern const char data_020d1c9c[];

InterviewScene *InterviewScene_Create(InterviewScene *s) {
    void *p;
    SpriteGroup_Construct(s);
    TouchBtnMgr_Construct(s->btnMgr);
    p = AppHeap_AllocObj(0x101b4);
    if (p != 0) {
        p = Canvas_Create(p);
    }
    s->canvas = p;
    s->field_6cc = g_ActiveSaveSlot;
    s->field_6d0 = (*g_ProfileMetaSaves[s->field_6cc])->interviewDone;
    return s;
}

InterviewScene *InterviewScene_Destroy(InterviewScene *s) {
    if (s->docDialog != 0) {
        DocDialog *d = s->docDialog;
        DocDialog_Destroy(d);
        AppHeap_FreeObj(d);
    }
    if (s->canvas != 0) {
        void *c = s->canvas;
        Canvas_Destroy(c);
        AppHeap_FreeObj(c);
    }
    SpriteGroup_UnloadSlot(s, 1, 0);
    TouchBtnMgr_Destroy(s->btnMgr);
    SpriteGroup_Destroy(s);
    return s;
}

void InterviewScene_InitScene(InterviewScene *s) {
    u8 mod;
    s32 msg;
    DocDialog *d;
    u16 *buf;
    s32 y, x;
    u16 pal0;
    u16 pal1;

    if (s->field_6d0 == 0) {
        mod = (u8)((*g_ProfileMetaSaves[s->field_6cc])->interviewCount % 7);
        g_InterviewQuestionIdx = mod;
        msg = mod * 2 + 0x34;
    } else {
        mod = (*g_ProfileMetaSaves[s->field_6cc])->interviewInterval;
        msg = mod * 2 + 0x35;
    }

    d = (DocDialog *)AppHeap_AllocObj(0x860);
    if (d != 0) {
        d = DocDialog_Create(d, g_AppMode, msg, 0, 4, 1, 0, 1, 1);
    }
    s->docDialog = d;
    DocDialog_Init(s->docDialog);

    if (s->field_6d0 != 0) {
        ProfileMetaBlock *e = *g_ProfileMetaSaves[s->field_6cc];
        u8 yr = e->interviewYear;
        u8 mo = e->interviewMonth;
        u8 dy = e->interviewDay;
        if (mod == 0 || mod == 1 || mod == 6) {
            u32 prev = SaveSystem_AddDaysToDate(yr, mo, dy, -1);
            mo = (u8)(prev >> 8);
            dy = (u8)prev;
        }
        DocDialog_SetIntArg(s->docDialog, 4, mo, 0);
        DocDialog_SetIntArg(s->docDialog, 5, dy, 0);
    }

    REG_DISPCNT_SUB &= 0xffcfffef;
    Fade_SetBlank(0);
    REG_BG3CNT = (REG_BG3CNT & 0x43) | 0x1c00;
    MI_DmaFill32(GXi_DmaId, G2S_GetBG0CharPtr(), 0, 0x8000);
    MI_DmaFill32(GXi_DmaId, G2S_GetBG1CharPtr(), 0, 0x8000);
    Gfx_SetMainBg3Offset(0x29, 0xd8);

    buf = (u16 *)AppHeap_AllocArray(0x800);
    for (y = 0; y < 0x20; y++) {
        for (x = 0; x < 0x20; x++) {
            buf[y * 0x20 + x] = (u16)((y * 0x20 + x) | 0xf000);
        }
    }
    DC_FlushRange(buf, 0x800);
    Gfx_LoadMainBg3Scr(buf, 0, 0x800);
    Gfx_LoadSubBg0Scr(buf, 0, 0x800);
    Gfx_LoadSubBg1Scr(buf, 0, 0x800);
    AppHeap_FreeArray(buf);

    FileLoader_LoadWithCallback(data_020d1adc, GX_LoadBGPltt, 0x1e0, 0x1e0, 0x20);
    if (s->field_6d0 != 0) {
        MenuBg_LoadHeaderBelt(Gfx_LoadSubBg3Scr, 0, GXS_LoadBG3Char, 0, 0, 1, GXS_LoadBGPltt, g_AppMode, 0);
    } else {
        FileLoader_LoadWithCallback(Locale_FormatAssetPath(data_020d1af8, -1), GXS_LoadBG3Char, 0, 0, 0);
        FileLoader_LoadWithCallback(Locale_FormatAssetPath(data_020d1b1c, -1), Gfx_LoadSubBg3Scr, 0, 0, 0);
    }

    FileLoader_LoadWithCallback(data_020d1b40, GXS_LoadOBJ, 0, 0, 0);
    FileLoader_LoadWithCallback(Locale_FormatAssetPath(data_020d1b5c, -1), GXS_LoadOBJ, 0, 0x5000, 0);
    FileLoader_LoadWithCallback(data_020d1b7c, GXS_LoadOBJPltt, 0, 0, 0);
    FileLoader_LoadWithCallback(data_020d1b98, GXS_LoadBG2Char, 0, 0, 0);
    FileLoader_LoadWithCallback(Locale_FormatAssetPath(data_020d1bb4, -1), GXS_LoadBG2Char, 0, 0x5000, 0);
    FileLoader_LoadWithCallback(data_020d1bd4, Gfx_LoadSubBg2Scr, 0, 0, 0);
    FileLoader_LoadWithCallback(data_020d1bf4, GXS_LoadBGPltt, 0, 0, 0);

    SpriteGroup_Init(s);
    SpriteGroup_LoadSlot(s, 1, 0, data_020d1c10, data_020d1c2c);
    Canvas_Init(s->canvas, 2, 1, 0);
    Canvas_AddDrawRect(s->canvas, 0x68, 8, 0x40, 0xb0);
    TouchBtnMgr_Reset(s->btnMgr);
    TouchBtnMgr_AddButton(s->btnMgr, 0, 0, 0x68, 8, 0x40, 0xb0);
    TouchBtnMgr_AddButton(s->btnMgr, 1, 1, 0x18, 0x60, 0x18, 0x60);
    TouchBtnMgr_AttachCanvas(s->btnMgr, s->canvas);

    s->state = 0;
    s->timer = 0;
    s->field_6bc = 0;
    s->field_6c0 = 0;
    s->field_6c4 = -1;
    s->field_6b0 = 0;
    s->field_6d4 = 0;
    s->field_6d8 = 0;
    s->field_6dc = 0;
    s->field_6e0 = 1;

    pal0 = 0x7fff;
    pal1 = 0;
    GX_LoadBGPltt(&pal0, 0, 2);
    GXS_LoadBGPltt(&pal0, 0, 2);
    GXS_LoadBGPltt(&pal1, 0x1e2, 2);

    if (g_PlayMode == PLAY_MODE_SUDOKU) {
        FileLoader_LoadWithCallback(data_020d1c48, GX_LoadBGPltt, 0x100, 0x180, 0x20);
        FileLoader_LoadWithCallback(data_020d1c64, GXS_LoadBGPltt, 0x100, 0x180, 0x20);
        FileLoader_LoadWithCallback(data_020d1c80, GX_LoadOBJPltt, 0x100, 0x180, 0x20);
        FileLoader_LoadWithCallback(data_020d1c9c, GXS_LoadOBJPltt, 0x100, 0x180, 0x20);
    }

    {
        void *tmp = AppHeap_AllocArray(0x6000);
        if (SaveSystem_RenderSignatureThumbnail(s->field_6cc, tmp) == 0) {
            MI_DmaFill32(GXi_DmaId, tmp, 0, 0x6000);
        }
        DC_FlushRange(tmp, 0x6000);
        GX_LoadBG3Char(tmp, 0, 0x6000);
        AppHeap_FreeArray(tmp);
    }

    if (s->field_6d0 != 0) {
        ProfileMetaSave *w = (ProfileMetaSave *)AppHeap_AllocObj(4);
        if (w != 0) {
            w = InterviewSave_Create(w);
        }
        if (InterviewSave_Load(w, s->field_6cc) == 0) {
            void *tmp = AppHeap_AllocArray(0x6000);
            Image_Decompress1bppTo4bpp(w->buf, tmp, 0x6000);
            DC_FlushRange(tmp, 0x6000);
            GXS_LoadBG1Char(tmp, 0, 0x6000);
            AppHeap_FreeArray(tmp);
        }
        if (w != 0) {
            InterviewSave_Destroy(w);
            AppHeap_FreeObj(w);
        }
    }

    if (s->field_6d0 == 0) {
        REG_BG3CNT_SUB = (REG_BG3CNT_SUB & ~3);
        REG_BG0CNT_SUB = (REG_BG0CNT_SUB & ~3) | 1;
        REG_BG1CNT_SUB = (REG_BG1CNT_SUB & ~3) | 2;
        REG_BG2CNT_SUB = (REG_BG2CNT_SUB & ~3) | 3;
    }

    Audio_StopBgm(0x28);
    REG_DISPCNT = (REG_DISPCNT & ~0x1f00) | 0x1f00;
    REG_DISPCNT_SUB = (REG_DISPCNT_SUB & ~0x1f00) | 0x1500;
}

void InterviewScene_Update(InterviewScene *s) {
    s32 btn = TouchBtnMgr_Update(s->btnMgr);
    InterviewScene_RenderSprites(s);
    DocDialog_Update(s->docDialog);
    if (s->field_6e0 != 0) {
        Canvas_Update(s->canvas);
    }
    if (s->field_6d8 == 0 && TouchBtnMgr_IsHeld(s->btnMgr) != 0 && btn == 0) {
        s->field_6d8 = 1;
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
                s->state = 7;
                s->timer = -1;
                break;
            case 0:
                break;
            }
        }
        break;
    case 1:
        if (s->field_6d8 != 0) {
            TouchBtnMgr_AddButton(s->btnMgr, 2, 0, 0xe0, 0x80, 0x20, 0x40);
        }
        if (TouchBtnMgr_IsTriggered(s->btnMgr) != 0) {
            s->field_6c4 = btn;
            s->field_6d4 = 1;
            if (btn == 1) {
                s->state = 4;
                Canvas_Clear(s->canvas, 0);
                s->field_6d8 = 0;
                TouchBtnMgr_RemoveButton(s->btnMgr, 2);
                Audio_PlaySeq(0x16);
            } else if (btn == 2) {
                if (s->field_6d0 == 0) {
                    s->field_6dc = 1;
                    if (g_PlayMode == PLAY_MODE_SUDOKU) {
                        if ((*g_SudokuSuspendSave)->playedGamesMask != 0xffff) {
                            s->field_6c8 = 0x82;
                        } else if ((*g_ProfileMetaSaves[g_ActiveSaveSlot])->sudokuTutorialSeen == 0) {
                            s->field_6c8 = 0x85;
                        } else {
                            s->field_6c8 = 0x7c;
                        }
                    } else {
                        s->field_6c8 = 0x18;
                    }
                    s->state++;
                    s->timer = -1;
                    s->field_6bc = 0;
                    s->field_6c0 = 0;
                } else if (s->field_6d0 == 1) {
                    TouchBtnMgr_RemoveButton(s->btnMgr, 0);
                    TouchBtnMgr_RemoveButton(s->btnMgr, 1);
                    s->field_6e0 = 0;
                    DocDialog_EnqueueMessage(s->docDialog, 0x42);
                    DocDialog_AdvancePage(s->docDialog);
                    s->state = 5;
                    s->timer = -1;
                    Audio_PlaySeq(7);
                } else {
                    (*g_ProfileMetaSaves[s->field_6cc])->interviewDone = 0;
                    SaveSystem_FlushSlotMeta(s->field_6cc);
                    if (g_PlayMode == PLAY_MODE_SUDOKU) {
                        if ((*g_SudokuSuspendSave)->playedGamesMask != 0xffff) {
                            s->field_6c8 = 0x82;
                        } else if ((*g_ProfileMetaSaves[g_ActiveSaveSlot])->sudokuTutorialSeen == 0) {
                            s->field_6c8 = 0x85;
                        } else {
                            s->field_6c8 = 0x7c;
                        }
                    } else {
                        s->field_6c8 = 0x18;
                    }
                    if (g_ProfileDaysPlayed[g_ActiveSaveSlot] >= 0x16e && g_PlayMode != PLAY_MODE_SUDOKU) {
                        DocDialog_EnqueueMessage(s->docDialog, 0xa6);
                    }
                    DocDialog_AdvancePage(s->docDialog);
                    s->state = 6;
                    s->timer = -1;
                }
                Audio_PlaySfx(0x13);
            }
        }
        break;
    case 2:
        if (s->field_6dc != 0) {
            InterviewScene_SaveAnswer(s);
            s->field_6dc = 0;
        }
        if (s->timer > 0xf) {
            if (s->field_6d0 != 0) {
                Audio_StopBgm(0x28);
            }
            s->state++;
            s->timer = -1;
            s->field_6bc = 0;
            s->field_6c0 = 0;
        }
        break;
    case 3:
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
    case 4:
        if (s->field_6c4 != btn) {
            s->field_6c4 = -1;
            s->state = 1;
        }
        break;
    case 5:
        if (s->timer > 0xf) {
            s->field_6c4 = -1;
            s->state = 1;
            s->field_6d0++;
            Gfx_SetSubBg0Offset(0xe0, 0);
            Gfx_SetSubBg1Offset(0x48, 0);
            REG_DISPCNT_SUB = (REG_DISPCNT_SUB & ~0x1f00) | 0x1b00;
        }
        break;
    case 6:
        if (s->timer == 0xf) {
            s->field_6c4 = -1;
        } else if (s->timer > 0xf && TouchBtnMgr_IsTriggered(s->btnMgr) != 0) {
            if (btn == 2) {
                s->field_6c4 = btn;
                switch (s->docDialog->textState == 4) {
                default:
                    s->state = 2;
                    s->timer = -1;
                    break;
                case 0:
                    switch (s->docDialog->textState == 1) {
                    default:
                        DocDialog_AdvancePage(s->docDialog);
                        break;
                    case 0:
                        break;
                    }
                    break;
                }
            }
            Audio_PlaySfx(0x13);
        }
        break;
    case 7:
        switch (s->docDialog->textState == 4) {
        default:
            s->state = 1;
            s->timer = -1;
            break;
        case 0:
            break;
        }
        break;
    }

    s->timer++;
    if (s->field_6e0 != 0) {
        void *src = Canvas_GetPixelBuffer(s->canvas);
        MI_DmaCopy32(GXi_DmaId, src, G2S_GetBG0CharPtr(), 0x6000);
    }
}
