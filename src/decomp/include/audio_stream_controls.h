#include "audio_system_init.h"
#ifdef AVOID_UB
typedef union AudioStreamFlags {AudioWord value;struct {unsigned active:1,running:1;unsigned reserved:30;} bits;} AudioStreamFlags;
#else
typedef union AudioStreamFlags {AudioWord value;struct {signed active:1,running:1;unsigned reserved:30;} bits;} AudioStreamFlags;
#endif
typedef struct AudioStreamState {
 ObjectLink link;AudioSystemHook hooks[2];AudioWord format;volatile AudioStreamFlags flags;
 AudioWord bytes;int segments;void (*callback)(int,int,void **,AudioWord,AudioWord,void *);void *argument;
 int block,gain,index;AudioWord mask;int count;AudioByte channels[16];
} AudioStreamState;
typedef struct AudioStreamChannel {void *buffer;int gain;} AudioStreamChannel;
extern AudioStreamChannel data_020e16c4[16];
extern AudioWord data_020e1674;
extern IntrusiveList data_020e1678;
extern unsigned short SND_CalcChannelVolume(int);
extern void SND_SetChannelVolume(AudioWord,AudioWord,AudioWord),SND_StartTimer(AudioWord,AudioWord,AudioWord,AudioWord);
extern void NNS_SndFreeAlarm(int),NNS_SndUnlockChannel(AudioWord);
extern void PM_DeletePreSleepCallback(AudioSystemHook *),PM_DeletePostSleepCallback(AudioSystemHook *);
extern void NNSi_SndStrmEndSleep(AudioStreamState *),NNSi_SndStrmBeginSleep(AudioStreamState *),NNSi_SndStrmShutdown(AudioStreamState *),NNSi_SndStrmForceStop(AudioStreamState *);
