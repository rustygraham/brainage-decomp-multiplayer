#ifndef RECOGNITION_RUNTIME_H
#define RECOGNITION_RUNTIME_H

typedef struct {
    int mode;
    int enabled;
    int timeout;
} RecognitionConfig;

typedef struct {
    int inputCount;
    int reserved4;
    int reserved8;
    int reservedC;
    int enabled;
    int reserved14;
    int reserved18;
    int reserved1C;
    int reserved20;
    char storage24[0x38 - 0x24];
    char windows[2][16];
    int reserved58;
    int floor;
    int limit;
    int interval;
    char counters[5];
    char flags[15];
    RecognitionConfig *configuration;
    RecognitionConfig *active;
    char reserved84[0x94 - 0x84];
    char data94[0x20];
    char dataB4[0x140];
    char reserved1F4[0x3b8 - 0x1f4];
    int reserved3B8;
    int reserved3BC;
} RecognitionRuntime;

void Asri_VadReset(RecognitionRuntime *);
void Asri_VadResetDefaults(RecognitionRuntime *);
void Asri_VadInit(RecognitionRuntime *, int, RecognitionConfig *);
int Asri_FilterbankGetBandCount(void);

#endif

