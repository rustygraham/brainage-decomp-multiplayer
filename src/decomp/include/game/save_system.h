#ifndef BRAINAGE_GAME_SAVE_SYSTEM_H
#define BRAINAGE_GAME_SAVE_SYSTEM_H

/* Canonical Wave 6 struct layouts for EEPROM/Flash SaveSystem blocks.
 * Merged verified byte offsets from savedata_blocks_0202e508.c,
 * game_0202b424.c, game_0202c9c8.c, and game_0202d8ec.c.
 */

#ifdef __cplusplus
extern "C" {
#endif

typedef struct SaveHeaderBlock {
    char magic[14];         /* +0x00 ("NOU-DRILL-DS ") */
    unsigned short version; /* +0x0e */
} SaveHeaderBlock; /* size: 0x10 */

typedef struct ProfileHeaderBlock {
    unsigned short birthYear;    /* +0x00 */
    unsigned char birthMonth;    /* +0x02 */
    unsigned char birthDay;      /* +0x03 */
    unsigned char isLeftHanded;  /* +0x04 */
    unsigned char readSetting;   /* +0x05 */
    unsigned char f06;           /* +0x06 */
    unsigned char isUsed;        /* +0x07 */
    unsigned char hasSignature;  /* +0x08 */
    unsigned char hasCustomStamp;/* +0x09 */
    unsigned char createdYear;   /* +0x0a */
    unsigned char createdMonth;  /* +0x0b */
    unsigned char createdDay;    /* +0x0c */
    unsigned char pad_0d;        /* +0x0d */
    unsigned short crc;          /* +0x0e */
} ProfileHeaderBlock; /* size: 0x10 */

typedef struct ProfileMetaBlock {
    unsigned int seq;               /* +0x00 */
    unsigned short dayRecordCount;  /* +0x04 */
    unsigned short playedGamesMask; /* +0x06 */
    unsigned int unlockedTipsMask;  /* +0x08 */
    unsigned short field_0c;        /* +0x0c */
    unsigned short interviewCount;  /* +0x0e */
    unsigned short pad_10;          /* +0x10 */
    unsigned short stampDays;       /* +0x12 */
    unsigned short unlockFlags;     /* +0x14 */
    unsigned char drawQuizPhase;    /* +0x16 */
    unsigned char drawQuizYear;     /* +0x17 */
    unsigned char drawQuizMonth;    /* +0x18 */
    unsigned char drawQuizDay;      /* +0x19 */
    unsigned char drawQuizTheme;    /* +0x1a */
    unsigned char interviewDone;    /* +0x1b */
    unsigned char interviewYear;    /* +0x1c */
    unsigned char interviewMonth;   /* +0x1d */
    unsigned char interviewDay;     /* +0x1e */
    unsigned char interviewInterval;/* +0x1f */
    unsigned char lastBrainAge;     /* +0x20 */
    unsigned char lastBrainAgeYear; /* +0x21 */
    unsigned char lastBrainAgeMonth;/* +0x22 */
    unsigned char lastBrainAgeDay;  /* +0x23 */
    unsigned char lastLoginYear;    /* +0x24 */
    unsigned char lastLoginMonth;   /* +0x25 */
    unsigned char lastLoginDay;     /* +0x26 */
    unsigned char sudokuTutorialSeen;/* +0x27 */
    unsigned char sudokuLessonSeen[3];/* +0x28 */
    unsigned char pad_2b[3];        /* +0x2b */
    unsigned short crc;             /* +0x2e */
} ProfileMetaBlock; /* size: 0x30 */

typedef struct DayRecordBlock {
    unsigned short scores[10]; /* +0x00 */
    unsigned char year;        /* +0x14 */
    unsigned char month;       /* +0x15 */
    unsigned char day;         /* +0x16 */
    unsigned char hasStamp;    /* +0x17 */
    short stampDx;             /* +0x18 */
    short stampDy;             /* +0x1a */
    unsigned short pad_1c;     /* +0x1c */
    unsigned short crc;        /* +0x1e */
} DayRecordBlock; /* size: 0x20 */

typedef struct DrawingQuizGlobalState {
    unsigned int seq;       /* +0x00 */
    unsigned char themeIdx; /* +0x04 */
    unsigned char phase;    /* +0x05 */
    unsigned short crc;     /* +0x06 */
} DrawingQuizGlobalState; /* size: 0x08 */

typedef struct RankingsBlock {
    unsigned int seq;              /* +0x000 */
    unsigned short scores[15][4][3];/* +0x004 (0x168 bytes -> 0x16c) */
    unsigned char counts[15][4];   /* +0x16c (0x3c bytes -> 0x1a8) */
    unsigned short pad_1a8;        /* +0x1a8 */
    unsigned short crc;            /* +0x1aa */
} RankingsBlock; /* size: 0x1ac */

typedef struct SignatureBlock {
    unsigned char compressed[0x6fc]; /* +0x000 */
    unsigned short size;             /* +0x6fc */
    unsigned short crc;              /* +0x6fe */
} SignatureBlock; /* size: 0x700 */

typedef struct DrawingSaveBlock {
    unsigned char compressed[0xbfe]; /* +0x000 */
    unsigned short crc;              /* +0xbfe */
} DrawingSaveBlock; /* size: 0xc00 */

typedef struct DlSudokuHdrBlock {
    unsigned char data[0x40]; /* +0x00 */
} DlSudokuHdrBlock; /* size: 0x40 */

typedef struct DlSudokuPuzzle {
    unsigned char data[0x5c]; /* +0x00 */
} DlSudokuPuzzle; /* size: 0x5c */

typedef struct DlSudokuPuzzleSet {
    unsigned char data[0x600]; /* +0x000 */
} DlSudokuPuzzleSet; /* size: 0x600 */

typedef struct SaveHeaderSave {
    SaveHeaderBlock *buf;
} SaveHeaderSave;

typedef struct ProfileHeaderSave {
    ProfileHeaderBlock *buf;
} ProfileHeaderSave;

typedef struct ProfileMetaSave {
    ProfileMetaBlock *buf;
} ProfileMetaSave;

typedef struct DayRecordSave {
    DayRecordBlock *buf;
} DayRecordSave;

typedef struct DrawingQuizStateSave {
    DrawingQuizGlobalState *buf;
} DrawingQuizStateSave;

typedef struct RankingsSave {
    RankingsBlock *buf;
} RankingsSave;

typedef struct SignatureSave {
    SignatureBlock *buf;
} SignatureSave;

typedef struct DrawingSave {
    DrawingSaveBlock *buf;
} DrawingSave;

typedef struct SaveDate {
    unsigned int year;  /* +0x00 */
    unsigned int month; /* +0x04 */
    unsigned int day;   /* +0x08 */
    unsigned int week;  /* +0x0c */
} SaveDate; /* size: 0x10 */

typedef struct SaveTime {
    unsigned int hour;   /* +0x00 */
    unsigned int minute; /* +0x04 */
    unsigned int second; /* +0x08 */
} SaveTime; /* size: 0x0c */

typedef struct MonthDaysTable {
    int days[12]; /* +0x00 */
} MonthDaysTable; /* size: 0x30 */

typedef struct SudokuSuspendBlock {
    unsigned int seq;          /* +0x000 */
    unsigned char data[0x19e]; /* +0x004 */
    unsigned short crc;        /* +0x1a2 */
} SudokuSuspendBlock; /* size: 0x1a4 */

typedef struct SaveDataBuf {
    unsigned char *buf;
} SaveDataBuf;

typedef struct SudokuSuspendSave {
    SudokuSuspendBlock *buf;
} SudokuSuspendSave;

/* Shared SaveSystem global state */
extern int g_SaveBackupReady;
extern unsigned short g_CardBackupLockId;
extern int g_ActiveSaveSlot;
extern unsigned short g_TodayRecordHistoryIdx;
extern unsigned short g_ProfileDaysPlayed[4];
extern unsigned char g_ProfileSlotExists[];
extern unsigned char g_ProfileMetaValidFlags[];
extern unsigned char g_DrawingQuizTopicIdx;
extern unsigned char g_InterviewQuestionIdx;
extern unsigned char g_DlSudokuSaveBusy;
extern int g_DlSudokuSaveResult;
extern int g_DlSudokuSaveSrc;

/* Shared SaveSystem core API */
extern void SaveSystem_CheckCardAlive(void);
extern void SaveSystem_ShowFatalError(int err);
extern void SaveSystem_FlushSlotMeta(int slot);
extern unsigned short SaveSystem_CalcChecksum(const void *buf, int len);
extern int SaveSystem_VerifyChecksum(const void *buf, int len, unsigned short crc);
extern int SaveSystem_ReadRaw(unsigned int src, void *dst, unsigned int len);
extern int SaveSystem_WriteRaw(unsigned int dst, const void *src, unsigned int len);
extern int SaveSystem_DateToDayNumber(unsigned int date);
extern int SaveSystem_CheckDrawingQuizEvent(int slot);
extern int SaveSystem_CheckInterviewEvent(int slot);
extern int SaveSystem_HasFutureDateRecord(void);
extern void SaveSystem_LoadCurrentSlotHistory(int slot);
extern void SaveSystem_LoadSlotTodayRecord(int slot);
extern void SaveSystem_LoadSudokuData(int slot);
extern void SaveSystem_ClearSlotStep(int slot, int idx);
extern int SaveSystem_RenderSignatureThumbnail(int slot, void *dst);

#ifdef __cplusplus
}
#endif

#endif /* BRAINAGE_GAME_SAVE_SYSTEM_H */
