#include "sound_public_init.h"
typedef struct AudioSystemHook {void (*callback)(void *);void *argument;struct AudioSystemHook *next;} AudioSystemHook;
extern AudioWord data_020e0d74,data_020e0d70,data_020e0d98,data_020e0d90,data_020e0d94,data_020e1744;
extern AudioWord data_020e175c[];
extern signed char data_020e0d6c;
extern AudioSystemHook data_020e0d78,data_020e0d84;
extern void SND_Init(void),NNSi_SndPlayerInit(void),NNSi_SndInitResourceMgr(void),NNSi_SndCaptureInit(void);
extern void NNSi_SndBeginSleep(void *),NNSi_SndEndSleep(void *),PM_PrependPreSleepCallback(AudioSystemHook *),PM_AppendPostSleepCallback(AudioSystemHook *);
extern void NNSi_SndCaptureBeginSleep(void),NNSi_SndCaptureEndSleep(void);
extern void SND_StopTimer(AudioWord,AudioWord,AudioWord,AudioWord),SND_UnlockChannel(AudioWord,AudioWord);
extern void SND_WaitForCommandProc(AudioWord);
