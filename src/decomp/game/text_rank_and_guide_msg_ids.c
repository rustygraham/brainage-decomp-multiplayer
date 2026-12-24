#include "game/scene_ids.h"
typedef int s32;

typedef struct {
    s32 rows[12][5];
} ScoreTable;

typedef struct {
    s32 vals[5];
} RankIds;

extern const ScoreTable data_020c6de8;
extern const RankIds data_020c6ce0;

s32 KawashimaScene_GetGuideMsgId(s32 id) {
    switch (id) {
    case SCENE_CALC_100:
    case SCENE_CALC_20:
    case SCENE_CALC_100_HARD:
        return 0x69;
    case SCENE_READING_ALOUD:
        return 0x6b;
    case SCENE_SYLLABLE_COUNT:
        return 0x6e;
    case SCENE_HEAD_COUNT_NORMAL:
        return 0x70;
    case SCENE_LOW_TO_HIGH:
        return 0x6f;
    case SCENE_TIME_LAPSE:
        return 0x72;
    case SCENE_VOICE_CALC:
        return 0x73;
    case SCENE_TRIANGLE_MATH_NORMAL:
        return 0x71;
    case SCENE_WORD_MEMORY:
        return 0x75;
    case SCENE_STROOP_50_ALT:
    case SCENE_STROOP_20:
    case SCENE_STROOP_50:
        return 0x74;
    case SCENE_CONNECT_MAZE_0:
    case SCENE_CONNECT_MAZE_1:
        return 0x77;
    case SCENE_SPEED_COUNTING:
        return 0x76;
    case SCENE_NUMBER_CRUNCHER:
        return 0x78;
    default:
        return 0x69;
    }
}

s32 Text_GetTrainingUnitMsgId(s32 id) {
    switch (id) {
    case SCENE_CALC_100:
    case SCENE_CALC_20:
    case SCENE_CALC_100_HARD:
    case SCENE_VOICE_CALC:
    case SCENE_TRIANGLE_MATH_NORMAL:
    case SCENE_TRIANGLE_MATH_HARD:
    case SCENE_READING_ALOUD:
        return 0x7f;
    case SCENE_LOW_TO_HIGH:
        return 0x81;
    case SCENE_HEAD_COUNT_NORMAL:
    case SCENE_HEAD_COUNT_HARD:
        return 0x82;
    case SCENE_SYLLABLE_COUNT:
        return 0x80;
    case SCENE_TIME_LAPSE:
        return 0x83;
    default:
        return 0x7f;
    }
}

s32 Text_GetTrainingRankMsgId(s32 id, s32 score, s32 param) {
    ScoreTable tbl = data_020c6de8;
    RankIds ids = data_020c6ce0;
    s32 row = 0;
    s32 mode = 0;
    s32 rank = -1;
    s32 i;
    switch (id) {
    case 0x11:
        mode = 2;
        if (param <= 1800) {
            return 0x6a;
        }
        break;
    case 0x10:
        row = 1;
        mode = 2;
        break;
    case 0x12:
        row = 2;
        mode = 2;
        break;
    case 0x6e:
        row = 3;
        break;
    case 0x2c:
        row = 4;
        mode = 2;
        break;
    case 0x47:
        row = 5;
        break;
    case 0x48:
        row = 6;
        break;
    case 0x2d:
        row = 7;
        break;
    case 0x44:
        row = 8;
        mode = 2;
        break;
    case 0x13:
        row = 9;
        mode = 2;
        break;
    case 0x20:
        row = 10;
        mode = 2;
        break;
    case 0x21:
        row = 11;
        mode = 2;
        break;
    }
    for (i = 0; i < 6; i++) {
        switch (mode) {
        case 0:
            if (score <= tbl.rows[row][i]) {
                rank = i;
            }
            break;
        case 1:
            if (score == tbl.rows[row][i]) {
                rank = i;
            }
            break;
        case 2:
            if (tbl.rows[row][i] <= score) {
                rank = i;
            }
            break;
        }
        if (rank != -1) {
            break;
        }
    }
    return ids.vals[rank];
}

s32 Text_GetTimeOfDayMsgId(s32 *hour) {
    s32 h = *hour;
    if (h >= 5 && h < 10) {
        return 0x19;
    }
    if (h >= 10 && h < 16) {
        return 0x1a;
    }
    if (h >= 16 && h < 18) {
        return 0x1b;
    }
    if (h >= 18 && h < 23) {
        return 0x1c;
    }
    return 0x1d;
}

s32 Text_GetDaysAwayMsgId(s32 days) {
    if (days == 0) {
        return 0x28;
    }
    if (days == 1) {
        return 0x29;
    }
    if (days == 2) {
        return 0x2a;
    }
    if (days == 3) {
        return 0x2b;
    }
    if (days == 4) {
        return 0x2c;
    }
    if (days == 5) {
        return 0x2d;
    }
    if (days == 6) {
        return 0x2e;
    }
    if (days >= 7 && days <= 13) {
        return 0x2f;
    }
    if (days >= 14 && days <= 20) {
        return 0x30;
    }
    if (days >= 21 && days <= 27) {
        return 0x31;
    }
    if (days >= 28 && days <= 59) {
        return 0x32;
    }
    return 0x33;
}
