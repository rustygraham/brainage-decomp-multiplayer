#include "sound_queue_init.h"
typedef void (*SoundCallback)(void *);
typedef struct SoundCallbackSlot {SoundCallback callback;void *argument;AudioByte generation,padding[3];} SoundCallbackSlot;
extern SoundCallbackSlot data_020d4a80[8];
extern void PXI_SetFifoRecvCallback(int,void (*)(int,int,int)),SNDi_PxiFifoCallback(int,int,int),SNDi_CallAlarmHandler(int);
extern int PXI_IsCallbackReady(int,int);
