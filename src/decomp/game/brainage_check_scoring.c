#include "game/ui_framework.h"
#include "game/engine.h"
#include "game/save_system.h"
#include "game/text_engine.h"
#include "game/recognition.h"
typedef unsigned char u8;
typedef unsigned short u16;
typedef unsigned int u32;
typedef int BOOL;

typedef struct {
    void *f0;
    void *f4;
    void *f8;
    void *fc;
} ResultScene58;

extern const char data_020cce60[];
extern const char data_020cce80[];
extern const char data_020cce94[];
extern const char data_020ccea8[];
extern const char data_020ccecc[];
extern const char data_020ccef0[];
extern const char data_020ccf0c[];
extern const char data_020ccf28[];
extern const char data_020cd260[];
extern const char data_020cd288[];
extern const int g_BrainAgeThresholds_Calc20[];
extern const int g_BrainAgeThresholds_WordMemory[];
extern const int g_BrainAgeThresholds_Stroop[];
extern const int g_BrainAgeThresholds_SpeedCount[];
extern const int g_BrainAgeThresholds_ConnectMaze[];
extern const int g_BrainAgeThresholds_NumberCrunch[];
extern int g_BrainAgeResultStatB;
extern int g_BrainAgeResultStatA;

extern int G2_GetBG0CharPtr(void);
extern int G2_GetBG0ScrPtr(void);
extern void GXS_LoadOBJ(void);
extern void MI_DmaFill32(void *dma, void *dst, int val, u32 size);
extern void OS_SPrintf(const char *buf, const char *fmt, int *a, int *b);
extern int SaveSystem_GetPlayerAge(void *p);
extern void FileLoader_ReadToBuffer(const char *path, void *dst, u32 size, int arg);
extern void *TextMgr_Create(void *p, int a1, int a2, int a3, int a4, int a5, int a6, int a7, int a8, const char *s);

int BrainAgeCheck_ScoreCalc20(int frames) {
    int ms = (frames * 1000) / 60;
    int age = 80;
    int i;
    for (i = 0; i < 61; i++) {
        if (ms < g_BrainAgeThresholds_Calc20[i]) {
            age = i + 20;
            break;
        }
    }
    return age;
}

int BrainAgeCheck_ScoreStroop(int frames) {
    int ms = (frames * 1000) / 60;
    int age = 80;
    int i;
    for (i = 0; i < 61; i++) {
        if (ms + 7716 < g_BrainAgeThresholds_Stroop[i]) {
            age = i + 20;
            break;
        }
    }
    return age;
}

int BrainAgeCheck_ScoreSpeedCount(int frames) {
    int ms = ((frames * 1000) / 60) * 697 / 927;
    int age = 80;
    int i;
    for (i = 0; i < 61; i++) {
        if (ms < g_BrainAgeThresholds_SpeedCount[i]) {
            age = i + 20;
            break;
        }
    }
    return age;
}

int BrainAgeCheck_ScoreWordMemory(int score) {
    int age = 80;
    int i;
    for (i = 0; i < 61; i++) {
        if (score > g_BrainAgeThresholds_WordMemory[i]) {
            age = i + 20;
            break;
        }
    }
    return age;
}

int BrainAgeCheck_ScoreConnectMaze(int frames) {
    int ms = (frames * 1000) / 60;
    int age = 80;
    int i;
    for (i = 0; i < 61; i++) {
        if (ms < g_BrainAgeThresholds_ConnectMaze[i]) {
            age = i + 20;
            break;
        }
    }
    return age;
}

int BrainAgeCheck_ScoreNumberCrunch(int frames) {
    int ms = (frames * 1000) / 60;
    int age = 80;
    int i;
    for (i = 0; i < 61; i++) {
        if (ms < g_BrainAgeThresholds_NumberCrunch[i]) {
            age = i + 20;
            break;
        }
    }
    return age;
}
