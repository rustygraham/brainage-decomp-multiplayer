#include "game/scene_ids.h"
#include "game/runtime_utils.h"
#include "sdk/nitro.h"
#include "game/engine.h"
#include "game/save_system.h"
#include "game/text_engine.h"
typedef unsigned char u8;
typedef signed char s8;
typedef unsigned short u16;
typedef short s16;
typedef unsigned int u32;
typedef int s32;

typedef void (*LoaderCb)(const void *src, u32 dst, u32 size);

typedef struct {
    const char *p[6];
} Path6;

extern const Path6 data_020c6d0c;

extern const char data_020cd2f8[];
extern const char data_020cd31c[];
extern const char data_020cd348[];
extern const char data_020cd374[];
extern const char data_020cd398[];
extern const char data_020cd3bc[];
extern const char data_020cd3e0[];
extern const char data_020cd404[];
extern const char data_020cd42c[];
extern const char data_020cd454[];
extern const char data_020cd478[];
extern const char data_020cd49c[];
extern const char data_020cd4c0[];
extern const char data_020cd4e4[];
extern const char data_020cd50c[];
extern const char data_020cd530[];
extern const char data_020cd554[];
extern const char data_020cd57c[];
extern const char data_020cd5a0[];
extern const char data_020cd5c4[];
extern const char data_020cd5ec[];
extern const char data_020cd610[];
extern const char data_020cd634[];
extern const char data_020cd65c[];
extern const char data_020cd684[];
extern const char data_020cd6a8[];
extern const char data_020cd6cc[];
extern const char data_020cd6f0[];
extern const char data_020cd714[];
extern const char data_020cd73c[];
extern const char data_020cd764[];
extern const char data_020cd788[];
extern const char data_020cd7ac[];
extern const char data_020cd7d0[];
extern const char data_020cd7f4[];
extern const char data_020cd81c[];
extern const char data_020cd844[];
extern const char data_020cd868[];
extern const char data_020cd890[];

extern const char data_020cd8b8[];
extern const char data_020cd8dc[];
extern const char data_020cd904[];
extern const char data_020cd928[];
extern const char data_020cd944[];
extern const char data_020cd960[];
extern const char data_020cd97c[];
extern const char data_020cd994[];
extern const char data_020cd9b0[];
extern const char data_020cd9c8[];
extern const char data_020cd9e8[];
extern const char data_020cda00[];
extern const char data_020cda1c[];
extern const char data_020cda34[];
extern const char data_020cda54[];
extern const char data_020cda70[];
extern const char data_020cda8c[];
extern const char data_020cdaa8[];
extern const char data_020cdac0[];
extern const char data_020cdadc[];
extern const char data_020cdaf4[];
extern const char data_020cdb18[];
extern const char data_020cdb3c[];
extern const char data_020cdb54[];
extern const char data_020cdb70[];
extern const char data_020cdb88[];
extern const char data_020cdbac[];
extern const char data_020cdbc4[];
extern const char data_020cdbe0[];
extern const char data_020cdbf8[];
extern const char data_020cdc18[];
extern const char data_020cdc38[];

extern s32 g_SaveCorruptNoticeFlag;
extern u8 g_TouchTriggered;

extern int SaveSystem_IsTipUnlocked(int slot, int bit);
extern void SaveSystem_UnlockTip(int slot, int bit);
extern void SaveSystem_ResetSlotSudoku(s32 slot);
extern int SaveSystem_ZeroMirroredRegion(u32 addr, u32 len);
extern void SaveSystem_LoadDrawingQuizState(void);
extern void SaveSystem_LoadRankings(void);
extern void SaveSystem_LoadAllSlotMeta(void);
extern void SaveSystem_LoadAllProfiles(void);
extern void SaveSystem_WriteHeader(void);
extern void Gfx_LoadMainBg0Scr(const void *src, u32 off, u32 size);
extern int Locale_GetLanguage(int a);
extern void FileLoader_ReadToBuffer(const char *input, void *destination, u32 count, u32 arg);
extern void *TextMgr_Create(void *m, s32 a1, s32 a2, s32 a3, void *b1, void *b2, s32 b3, s32 c1, s32 c2, const char *path);

void KawashimaScene_BlitLargeDigit(int digit, const u8 *src, u8 *dst, int blankZero) {
    int i;
    const u8 *p;
    digit = Math_ClampInt(digit, 0, 9);
    p = src + (digit << 10);
    if (blankZero != 0 && digit == 0) {
        for (i = 0; i < 5; i++) {
            MI_DmaFill32(GXi_DmaId, dst, 0, 0xc0);
            dst += 0x400;
        }
    } else {
        for (i = 0; i < 5; i++) {
            MI_DmaCopy32(GXi_DmaId, p, dst, 0xc0);
            p += 0xc0;
            dst += 0x400;
        }
    }
}

void KawashimaScene_PatchGuideEraseTiles(void *unused) {
    int lang = Locale_GetLanguage(-1);
    u8 *buf;
    int i;
    (void)unused;
    if (lang == 0) {
        return;
    }
    buf = (u8 *)AppHeap_Alloc(0x3000, 0);
    FileLoader_ReadToBuffer(data_020cdc38, buf, 0x3000, 0);
    for (i = 0; i < 12; i++) {
        GXS_LoadBG0Char(buf + (lang - 1) * 0x60 + i * 0x400, 0x3000 + i * 0x400, 0x60);
    }
    AppHeap_Free(buf);
}

void *LogoScene_Create(void *self) {
    return self;
}

void LogoScene_Destroy(void *self) {
    (void)self;
}

void LogoScene_InitScene(LogoScene *s) {
    u16 white;
    void *tm;

    if (g_CurSceneId == SCENE_LOGO_NINTENDO) {
        Gfx_ResetDisplayMode(3);
        FileLoader_LoadWithCallback(data_020cd97c, GX_LoadBG0Char, 0, 0, 0);
        FileLoader_LoadWithCallback(Locale_FormatAssetPath(data_020cd994, -1), GX_LoadBG0Char, 0, 0x5000, 0x3000);
        FileLoader_LoadWithCallback(data_020cd9b0, GX_LoadBGPltt, 0, 0, 0);
        FileLoader_LoadWithCallback(data_020cd9c8, Gfx_LoadMainBg0Scr, 0, 0, 0);
        FileLoader_LoadWithCallback(data_020cd9e8, GXS_LoadBG0Char, 0, 0, 0);
        FileLoader_LoadWithCallback(Locale_FormatAssetPath(data_020cda00, -1), GXS_LoadBG0Char, 0, 0x5000, 0x3000);
        FileLoader_LoadWithCallback(data_020cda1c, GXS_LoadBGPltt, 0, 0, 0);
        FileLoader_LoadWithCallback(data_020cda34, Gfx_LoadSubBg0Scr, 0, 0, 0);
    } else if (g_CurSceneId == SCENE_LOGO_CAUTION) {
        GXx_SetMasterBrightness_(&REG_MASTER_BRIGHT, -16);
        GXx_SetMasterBrightness_(&REG_MASTER_BRIGHT_SUB, -16);
        Gfx_ResetDisplayMode(3);
        FileLoader_LoadWithCallback(data_020cda54, GX_LoadBG0Char, 0, 0, 0);
        FileLoader_LoadWithCallback(data_020cda70, GX_LoadBGPltt, 0, 0, 0);
        FileLoader_LoadWithCallback(data_020cda8c, Gfx_LoadMainBg0Scr, 0, 0, 0);
        FileLoader_LoadWithCallback(data_020cdaa8, GXS_LoadBG0Char, 0, 0, 0);
        FileLoader_LoadWithCallback(Locale_FormatAssetPath(data_020cdac0, -1), GXS_LoadBG0Char, 0, 0x5000, 0x3000);
        FileLoader_LoadWithCallback(data_020cdadc, GXS_LoadBGPltt, 0, 0, 0);
        if (g_SaveCorruptNoticeFlag != 0) {
            FileLoader_LoadWithCallback(data_020cdaf4, Gfx_LoadSubBg0Scr, 0, 0, 0);
        } else {
            FileLoader_LoadWithCallback(data_020cdb18, Gfx_LoadSubBg0Scr, 0, 0, 0);
        }
        HW_DB_BG_PLTT_VU16[0] = 0x7fff;
    } else {
        Fade_SetBlank(0);
        Gfx_ResetDisplayMode(3);
        FileLoader_LoadWithCallback(data_020cdb3c, GX_LoadBG0Char, 0, 0, 0);
        FileLoader_LoadWithCallback(Locale_FormatAssetPath(data_020cdb54, -1), GX_LoadBG0Char, 0, 0x5000, 0x3000);
        FileLoader_LoadWithCallback(data_020cdb70, GX_LoadBGPltt, 0, 0, 0);
        FileLoader_LoadWithCallback(data_020cdb88, Gfx_LoadMainBg0Scr, 0, 0, 0);
        FileLoader_LoadWithCallback(data_020cdbac, GXS_LoadBG0Char, 0, 0, 0);
        FileLoader_LoadWithCallback(Locale_FormatAssetPath(data_020cdbc4, -1), GXS_LoadBG0Char, 0, 0x5000, 0x3000);
        FileLoader_LoadWithCallback(data_020cdbe0, GXS_LoadBGPltt, 0, 0, 0);
        FileLoader_LoadWithCallback(data_020cdbf8, Gfx_LoadSubBg0Scr, 0, 0, 0);
    }

    s->timer = 0;
    s->state = 0;
    white = 0xffff;
    GX_LoadBGPltt(&white, 0, 2);
    GXS_LoadBGPltt(&white, 0, 2);
    tm = AppHeap_AllocObj(0xf8);
    if (tm != 0) {
        tm = TextMgr_Create(tm, 0, 0, 0, G2S_GetBG1CharPtr(), G2S_GetBG1ScrPtr(), 8, 2, 1, data_020cdc18);
    }
    TextMgr_LoadPalette(0, 8, 1, 8, 1);
    TextMgr_ClearWindow(tm, 0, 1);
    TextMgr_DrawMessageById(tm, 0, 0, 0xb4, 0x19, 0, 1, 1, 0x60, 0x80);
    if (tm != 0) {
        TextMgr_Destroy(tm);
        AppHeap_FreeObj(tm);
    }
    REG_DISPCNT = (REG_DISPCNT & ~0x1f00u) | 0x100u;
    REG_DISPCNT_SUB = (REG_DISPCNT_SUB & ~0x1f00u) | 0x100u;
}

void LogoScene_Update(LogoScene *s) {
    switch (s->state) {
    case 0:
        if (s->timer == 0) {
            if (g_CurSceneId == SCENE_LOGO_NINTENDO) {
                if (g_FadeMode == 0) {
                    g_FadeMode = g_FadeNextMode;
                    g_FadeDirection = 1;
                    g_FadeScreenMask = 3;
                    g_FadeDuration = 0x10;
                    g_FadeTimer = 0;
                }
            } else if (g_CurSceneId == SCENE_LOGO_CAUTION) {
                if (g_FadeMode == 0) {
                    g_FadeMode = 1;
                    g_FadeDirection = 1;
                    g_FadeScreenMask = 3;
                    g_FadeDuration = 0x10;
                    g_FadeTimer = 0;
                }
            } else {
                if (g_FadeMode == 0) {
                    g_FadeMode = g_FadeNextMode;
                    g_FadeDirection = 1;
                    g_FadeScreenMask = 3;
                    g_FadeDuration = 0x10;
                    g_FadeTimer = 0;
                }
            }
        } else {
            switch (g_FadeMode == 0) {
            default:
                s->state++;
                s->timer = -1;
                break;
            case 0:
                break;
            }
        }
        break;
    case 1:
        if (g_CurSceneId == SCENE_LOGO_NINTENDO) {
            if (s->timer == 0x3c || g_TouchTriggered != 0 || (u16)(g_PadTriggered & 0xcf3) != 0) {
                s->state++;
                s->timer = -1;
            }
        } else if (g_CurSceneId == SCENE_LOGO_CAUTION) {
            if (g_SaveCorruptNoticeFlag != 0) {
                switch (s->timer) {
                case 1:
                    {
                        int i;
                        SaveSystem_ZeroMirroredRegion(0x100, 0x100);
                        SaveSystem_ZeroMirroredRegion(0x200, 0x400);
                        SaveSystem_ZeroMirroredRegion(0x80, 8);
                        SaveSystem_WriteHeader();
                        for (i = 0; i < 4; i++) {
                            SaveSystem_ResetSlotSudoku(i);
                        }
                        SaveSystem_ZeroMirroredRegion(0x79a4, 0x1a4);
                    }
                    break;
                case 0x1e:
                    s->state++;
                    g_SaveCorruptNoticeFlag = 0;
                    break;
                }
            } else {
                if (s->timer == 0xb4 || g_TouchTriggered != 0 || (u16)(g_PadTriggered & 0xcf3) != 0) {
                    s->state++;
                }
            }
            if (s->state > 1) {
                s->timer = -1;
                if (g_SaveBackupReady == 0) {
                    SaveSystem_ShowFatalError(0);
                }
                SaveSystem_LoadAllProfiles();
                SaveSystem_LoadAllSlotMeta();
                SaveSystem_LoadRankings();
                SaveSystem_LoadDrawingQuizState();
            }
        } else {
            if (s->timer == 0x78) {
                s->state++;
                s->timer = -1;
            }
        }
        break;
    case 2:
        if (g_CurSceneId == SCENE_LOGO_NINTENDO) {
            if (s->timer == 0) {
                if (g_FadeMode == 0) {
                    g_FadeMode = 2;
                    g_FadeDirection = 0;
                    g_FadeScreenMask = 3;
                    g_FadeDuration = 0x10;
                    g_FadeTimer = 0;
                }
            } else {
                switch (g_FadeMode == 0) {
                default:
                    g_NextSceneId = SCENE_TITLE;
                    break;
                case 0:
                    break;
                }
            }
        } else if (g_CurSceneId == SCENE_LOGO_CAUTION) {
            if (s->timer == 0) {
                if (g_FadeMode == 0) {
                    g_FadeMode = 2;
                    g_FadeDirection = 0;
                    g_FadeScreenMask = 3;
                    g_FadeDuration = 0x10;
                    g_FadeTimer = 0;
                }
            } else {
                switch (g_FadeMode == 0) {
                default:
                    g_NextSceneId = SCENE_LOGO_NINTENDO;
                    break;
                case 0:
                    break;
                }
            }
        } else {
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
                    g_NextSceneId = SCENE_OPTION_MENU;
                    break;
                case 0:
                    break;
                }
            }
        }
        break;
    }
    s->timer++;
}

void MenuBg_LoadHeaderBelt(LoaderCb cb0, u32 off0, LoaderCb cb1, u32 off1, int idx, int col, LoaderCb cb2, int mode, int flag) {
    u8 *buf = (u8 *)AppHeap_AllocArray(0x6000);
    Path6 paths = data_020c6d0c;

    if (cb1 != 0) {
        u8 *src;
        u32 dst;
        int i;
        DC_FlushRange(buf, 0x6000);
        MI_DmaFill32(GXi_DmaId, buf, 0, 0x6000);
        cb1(buf, off1, 0x4000);
        FileLoader_ReadToBuffer(Locale_FormatAssetPath(paths.p[idx], -1), buf, 0x6000, 0);
        src = buf + (col << 7);
        dst = off1;
        for (i = 0; i < 24; i++) {
            cb1(src, dst, 0x80);
            src += 0x400;
            dst += 0x80;
        }
        FileLoader_LoadWithCallback(data_020cd8b8, cb1, 0, off1 + 0xc00, 0);
    }
    if (cb0 != 0) {
        if (flag != 0) {
            FileLoader_LoadWithCallback(data_020cd8dc, cb0, 0, off0, 0);
        } else {
            FileLoader_LoadWithCallback(data_020cd904, cb0, 0, off0, 0);
        }
    }
    if (cb2 != 0) {
        FileLoader_LoadWithCallback(data_020cd928, cb2, 0x180, 0x180, 0x60);
        if (mode == 0) {
            if (g_PlayMode == PLAY_MODE_SUDOKU) {
                FileLoader_LoadWithCallback(data_020cd944, cb2, 0x100, 0x180, 0x20);
            }
        } else {
            FileLoader_LoadWithCallback(data_020cd960, cb2, (mode == 1) ? 0x160 : 0x140, 0x180, 0x20);
        }
    }
    AppHeap_FreeArray(buf);
}

void KawashimaScene_GetGameBannerInfo(int id, int *outA, int *outB) {
    switch (id) {
    case SCENE_CALC_20:
        *outA = 1;
        *outB = 0;
        break;
    case SCENE_CALC_100:
    case SCENE_CALC_100_HARD:
        *outA = 0;
        *outB = 7;
        break;
    case SCENE_READING_ALOUD:
        *outA = 1;
        *outB = 1;
        break;
    case SCENE_SYLLABLE_COUNT:
        *outA = 1;
        *outB = 4;
        break;
    case SCENE_HEAD_COUNT_NORMAL:
    case SCENE_HEAD_COUNT_HARD:
        *outA = 1;
        *outB = 5;
        break;
    case SCENE_LOW_TO_HIGH:
        *outA = 1;
        *outB = 7;
        break;
    case SCENE_TIME_LAPSE:
        *outA = 1;
        *outB = 6;
        break;
    case SCENE_VOICE_CALC:
        *outA = 1;
        *outB = 3;
        break;
    case SCENE_TRIANGLE_MATH_NORMAL:
    case SCENE_TRIANGLE_MATH_HARD:
        *outA = 1;
        *outB = 2;
        break;
    case SCENE_WORD_MEMORY:
        *outA = 2;
        *outB = 4;
        break;
    case SCENE_STROOP_50_ALT:
    case SCENE_STROOP_20:
    case SCENE_STROOP_50:
        *outA = 2;
        *outB = 3;
        break;
    case SCENE_CONNECT_MAZE_0:
    case SCENE_CONNECT_MAZE_1:
        *outA = 2;
        *outB = 1;
        break;
    case SCENE_SPEED_COUNTING:
        *outA = 2;
        *outB = 2;
        break;
    case SCENE_NUMBER_CRUNCHER:
        *outA = 2;
        *outB = 0;
        break;
    }
}

int KawashimaScene_PickDailyTipMsgId(void) {
    int idx;
    int found = 0;
    int i;
    int res;
    for (i = 0; i < 0x17; i++) {
        if (SaveSystem_IsTipUnlocked(g_ActiveSaveSlot, i) == 0) {
            idx = i;
            found = 1;
            break;
        }
    }
    if (found != 0) {
        res = Math_ClampInt(idx + 0x86, 0x86, 0x9c);
        SaveSystem_UnlockTip(g_ActiveSaveSlot, idx);
    } else {
        res = Rng_Next(0x17) + 0x86;
    }
    return res;
}

void KawashimaScene_GetGuideGfxPaths(int id, char **outA, const char **outB) {
    switch (id) {
    case SCENE_CALC_100:
    case SCENE_CALC_20:
    case SCENE_CALC_100_HARD:
        *outA = Locale_FormatAssetPath(data_020cd2f8, -1);
        if (g_IsLeftHanded != 0) { *outB = data_020cd31c; } else { *outB = data_020cd348; }
        break;
    case SCENE_READING_ALOUD:
        *outA = Locale_FormatAssetPath(data_020cd374, -1);
        if (g_IsLeftHanded != 0) { *outB = data_020cd398; } else { *outB = data_020cd3bc; }
        break;
    case SCENE_SYLLABLE_COUNT:
        *outA = Locale_FormatAssetPath(data_020cd3e0, -1);
        if (g_IsLeftHanded != 0) { *outB = data_020cd404; } else { *outB = data_020cd42c; }
        break;
    case SCENE_HEAD_COUNT_NORMAL:
        *outA = Locale_FormatAssetPath(data_020cd454, -1);
        if (g_IsLeftHanded != 0) { *outB = data_020cd478; } else { *outB = data_020cd49c; }
        break;
    case SCENE_LOW_TO_HIGH:
        *outA = Locale_FormatAssetPath(data_020cd4c0, -1);
        if (g_IsLeftHanded != 0) { *outB = data_020cd4e4; } else { *outB = data_020cd50c; }
        break;
    case SCENE_TIME_LAPSE:
        *outA = Locale_FormatAssetPath(data_020cd530, -1);
        if (g_IsLeftHanded != 0) { *outB = data_020cd554; } else { *outB = data_020cd57c; }
        break;
    case SCENE_VOICE_CALC:
        *outA = Locale_FormatAssetPath(data_020cd5a0, -1);
        if (g_IsLeftHanded != 0) { *outB = data_020cd5c4; } else { *outB = data_020cd5ec; }
        break;
    case SCENE_TRIANGLE_MATH_NORMAL:
        *outA = Locale_FormatAssetPath(data_020cd610, -1);
        if (g_IsLeftHanded != 0) { *outB = data_020cd634; } else { *outB = data_020cd65c; }
        break;
    case SCENE_WORD_MEMORY:
        *outA = Locale_FormatAssetPath(data_020cd684, -1);
        if (g_IsLeftHanded != 0) { *outB = data_020cd6a8; } else { *outB = data_020cd6cc; }
        break;
    case SCENE_STROOP_50_ALT:
    case SCENE_STROOP_20:
    case SCENE_STROOP_50:
        *outA = Locale_FormatAssetPath(data_020cd6f0, -1);
        if (g_IsLeftHanded != 0) { *outB = data_020cd714; } else { *outB = data_020cd73c; }
        break;
    case SCENE_CONNECT_MAZE_0:
    case SCENE_CONNECT_MAZE_1:
        *outA = Locale_FormatAssetPath(data_020cd764, -1);
        if (g_IsLeftHanded != 0) { *outB = data_020cd788; } else { *outB = data_020cd7ac; }
        break;
    case SCENE_SPEED_COUNTING:
        *outA = Locale_FormatAssetPath(data_020cd7d0, -1);
        if (g_IsLeftHanded != 0) { *outB = data_020cd7f4; } else { *outB = data_020cd81c; }
        break;
    case SCENE_NUMBER_CRUNCHER:
        *outA = Locale_FormatAssetPath(data_020cd844, -1);
        if (g_IsLeftHanded != 0) { *outB = data_020cd868; } else { *outB = data_020cd890; }
        break;
    }
}