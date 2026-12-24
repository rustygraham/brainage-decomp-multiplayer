#include "game/scene_ids.h"
#include "sdk/msl.h"
#include "game/game_ids.h"
#include "game/engine.h"
#include "game/save_system.h"
typedef unsigned char u8;
typedef unsigned short u16;
typedef unsigned int u32;
typedef int s32;

typedef struct {
    u8 *buf;
} SaveObj;

typedef struct {
    s32 v[6];
} Tbl6;

extern const Tbl6 data_020c6cf4;
extern const Tbl6 data_020c6d24;
extern const char data_020cd2b0[];
extern const char data_020cd2d0[];
extern const char data_020cd2d4[];
extern const char data_020cd2f4[];
extern SaveObj *g_ProfileMetaSaves[4];
extern s32 g_LastResultRankValue;
extern char g_TextFormatScratchBuf[];

extern void SpriteGroup_LoadSlot(void *a0, s32 a1, s32 a2, s32 a3, s32 a4);
extern s32 Result_GetSpeedRank(s32 a0, s32 a1);
extern void SpeedRankAnim_Init(void *a0, s32 idx, void *a2, s32 a3, s32 a4);
extern const char *Bmg_GetMessage(void *obj, s32 id);
extern int Bmg_Destroy(void *obj);
extern void *Bmg_Create(void *obj, void *data);

static inline void del_83648(void *p) {
    if (p != 0) {
        Bmg_Destroy(p);
        AppHeap_FreeObj(p);
    }
}

char *Text_PopUnlockMessage(void *unused, u32 *flags, s32 *out_msg, s32 *out_days) {
    s32 days = *(u16 *)(g_ProfileMetaSaves[g_ActiveSaveSlot]->buf + 0x12);
    s32 str_id = -1;

    if ((*flags & 1) != 0) {
        *flags &= ~1U;
        *out_msg = 0x9f;
        *out_days = 1;
        str_id = 0x5d;
    } else if ((*flags & 2) != 0) {
        *flags &= ~2U;
        *out_msg = 0xa0;
        *out_days = 2;
        str_id = 0x5c;
    } else if ((*flags & 4) != 0) {
        *flags &= ~4U;
        *out_msg = 0xa0;
        *out_days = 3;
        str_id = 0x5e;
    } else if ((*flags & 0x20) != 0) {
        *flags &= ~0x20U;
        if (days < 0xd) {
            *out_msg = 0xa7;
        } else {
            *out_msg = 0xa0;
            *out_days = 0xd;
        }
        str_id = 0x5f;
    } else if ((*flags & 0x40) != 0) {
        *flags &= ~0x40U;
        *out_msg = 0xa0;
        *out_days = 0xf;
        str_id = 0x60;
    } else if ((*flags & 0x100) != 0) {
        *flags &= ~0x100U;
        *out_msg = 0xa0;
        *out_days = 0x14;
        str_id = 0x61;
    } else if ((*flags & 0x10) != 0) {
        *flags &= ~0x10U;
        if (days < 0xb) {
            *out_msg = 0xa8;
        } else {
            *out_msg = 0xa2;
            *out_days = 0xb;
        }
        str_id = 0x5a;
    } else if ((*flags & 8) != 0) {
        *flags &= ~8U;
        *out_msg = 0xa2;
        *out_days = 9;
        str_id = 0x5e;
    } else if ((*flags & 0x80) != 0) {
        *flags &= ~0x80U;
        *out_msg = 0xa2;
        *out_days = 0x11;
        str_id = 0x5f;
    } else if ((*flags & 0x200) != 0) {
        *flags &= ~0x200U;
        *out_msg = 0xa4;
        *out_days = 5;
    } else if ((*flags & 0x400) != 0) {
        *flags &= ~0x400U;
        *out_msg = 0xa3;
        *out_days = 7;
    }

    if (str_id != -1) {
        void *obj = AppHeap_AllocObj(0x14);
        if (obj != 0) {
            obj = Bmg_Create(obj, Locale_FormatAssetPath(data_020cd2d4, -1));
        }
        sprintf(g_TextFormatScratchBuf, data_020cd2f4, Bmg_GetMessage(obj, str_id));
        del_83648(obj);
        return g_TextFormatScratchBuf;
    }
    return 0;
}

void SpeedRankAnim_LoadAndInit(void *a0, void *a1, s32 a2, s32 a3) {
    Tbl6 t1 = data_020c6d24;
    Tbl6 t2 = data_020c6cf4;
    s32 idx = Result_GetSpeedRank(g_LastGameSceneId, g_LastResultRankValue);
    if (idx != -1) {
        SpriteGroup_LoadSlot(a1, a2, a3, t1.v[idx], t2.v[idx]);
    }
    SpeedRankAnim_Init(a0, idx, a1, a2, a3);
}

s32 GameId_FromSceneId(s32 scene) {
    switch (scene) {
    case SCENE_CALC_20: return GAME_ID_CALC_20;
    case SCENE_CALC_100:
    case SCENE_CALC_100_HARD: return GAME_ID_CALC_100;
    case SCENE_READING_ALOUD: return GAME_ID_READING_ALOUD;
    case SCENE_SYLLABLE_COUNT: return GAME_ID_SYLLABLE_COUNT;
    case SCENE_HEAD_COUNT_NORMAL:
    case SCENE_HEAD_COUNT_HARD: return GAME_ID_HEAD_COUNT;
    case SCENE_LOW_TO_HIGH: return GAME_ID_LOW_TO_HIGH;
    case SCENE_TIME_LAPSE: return GAME_ID_TIME_LAPSE;
    case SCENE_VOICE_CALC: return GAME_ID_VOICE_CALC;
    case SCENE_TRIANGLE_MATH_NORMAL:
    case SCENE_TRIANGLE_MATH_HARD: return GAME_ID_TRIANGLE_MATH;
    case SCENE_WORD_MEMORY: return GAME_ID_WORD_MEMORY;
    case SCENE_STROOP_50_ALT:
    case SCENE_STROOP_20:
    case SCENE_STROOP_50: return GAME_ID_STROOP;
    case SCENE_CONNECT_MAZE_0:
    case SCENE_CONNECT_MAZE_1: return GAME_ID_CONNECT_MAZE;
    case SCENE_SPEED_COUNTING: return GAME_ID_SPEED_COUNTING;
    case SCENE_NUMBER_CRUNCHER: return GAME_ID_NUMBER_CRUNCHER;
    default: return GAME_ID_BRAIN_AGE_CHECK;
    }
}

char *Text_GetSceneTitle(s32 scene) {
    void *obj = AppHeap_AllocObj(0x14);
    s32 str_id;
    if (obj != 0) {
        obj = Bmg_Create(obj, Locale_FormatAssetPath(data_020cd2b0, -1));
    }
    switch (scene) {
    case SCENE_STROOP_20:
    case SCENE_STROOP_50: str_id = 0x62; break;
    case SCENE_WORD_MEMORY: str_id = 0x63; break;
    case SCENE_CONNECT_MAZE_1: str_id = 0x65; break;
    case SCENE_SPEED_COUNTING: str_id = 0x64; break;
    case SCENE_NUMBER_CRUNCHER: str_id = 0x66; break;
    case SCENE_TIME_LAPSE: str_id = 0x60; break;
    case SCENE_SYLLABLE_COUNT: str_id = 0x5c; break;
    case SCENE_HEAD_COUNT_NORMAL:
    case SCENE_HEAD_COUNT_HARD: str_id = 0x5e; break;
    case SCENE_LOW_TO_HIGH: str_id = 0x5d; break;
    case SCENE_READING_ALOUD: str_id = 0x5b; break;
    case SCENE_TRIANGLE_MATH_NORMAL:
    case SCENE_TRIANGLE_MATH_HARD: str_id = 0x5f; break;
    case SCENE_VOICE_CALC: str_id = 0x61; break;
    case SCENE_CALC_20: str_id = 0x59; break;
    case SCENE_CALC_100:
    case SCENE_CALC_100_HARD:
    default: str_id = 0x5a; break;
    }
    sprintf(g_TextFormatScratchBuf, data_020cd2d0, Bmg_GetMessage(obj, str_id));
    del_83648(obj);
    return g_TextFormatScratchBuf;
}
