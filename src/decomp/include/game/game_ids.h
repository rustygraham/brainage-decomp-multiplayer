#ifndef BRAINAGE_GAME_IDS_H
#define BRAINAGE_GAME_IDS_H

#ifdef __cplusplus
extern "C" {
#endif

typedef enum GameId {
    GAME_ID_CALC_20         = 0,  /* 0x00: Calculations x20 (timed, asc) */
    GAME_ID_CALC_100        = 1,  /* 0x01: Calculations x100 (timed, asc) */
    GAME_ID_VOICE_CALC      = 2,  /* 0x02: Voice Calculation (timed, asc) */
    GAME_ID_TRIANGLE_MATH   = 3,  /* 0x03: Triangle Math (timed, asc) */
    GAME_ID_READING_ALOUD   = 4,  /* 0x04: Reading Aloud (syllables/s, desc) */
    GAME_ID_SYLLABLE_COUNT  = 5,  /* 0x05: Syllable Count (timed, asc) */
    GAME_ID_TIME_LAPSE      = 6,  /* 0x06: Time Lapse (timed, asc) */
    GAME_ID_LOW_TO_HIGH     = 7,  /* 0x07: Low to High / Flash Memory (score, desc) */
    GAME_ID_HEAD_COUNT      = 8,  /* 0x08: Head Count (correct count, desc) */
    GAME_ID_BRAIN_AGE_CHECK = 9,  /* 0x09: Brain Age Check / default (age, asc) */
    GAME_ID_STROOP          = 10, /* 0x0a: Stroop Test (timed, asc) */
    GAME_ID_CONNECT_MAZE    = 11, /* 0x0b: Connect Maze (timed, asc) */
    GAME_ID_NUMBER_CRUNCHER = 12, /* 0x0c: Number Cruncher (timed, asc) */
    GAME_ID_SPEED_COUNTING  = 13, /* 0x0d: Speed Counting (timed, asc) */
    GAME_ID_WORD_MEMORY     = 14, /* 0x0e: Word Memory (words recalled, desc) */
    GAME_ID_COUNT           = 15
} GameId;

typedef enum SpeedRank {
    SPEED_RANK_NONE    = -1,
    SPEED_RANK_WALKING = 0,
    SPEED_RANK_BICYCLE = 1,
    SPEED_RANK_CAR     = 2,
    SPEED_RANK_TRAIN   = 3,
    SPEED_RANK_PLANE   = 4,
    SPEED_RANK_ROCKET  = 5,
    SPEED_RANK_COUNT   = 6
} SpeedRank;

typedef enum FadeMode {
    FADE_MODE_NONE           = 0,
    FADE_MODE_BLACK          = 1,
    FADE_MODE_WHITE          = 2,
    FADE_MODE_WHITE_SCANLINE = 3
} FadeMode;

#ifdef __cplusplus
}
#endif

#endif /* BRAINAGE_GAME_IDS_H */
