#include "audio_system_buffers.h"
extern AudioByte data_020e1748[];
extern int OS_ReceiveMessage(void *,void *,int),NNSi_SndFaderIsFinished(AudioCurve *);
extern void NNSi_SndFaderUpdate(AudioCurve *),NNSi_SndCaptureStop(void);
extern void NNS_SndUnlockCapture(AudioWord),NNS_SndUnlockChannel(AudioWord),NNS_SndFreeAlarm(int);
extern void SND_SetOutputSelector(AudioWord,AudioWord,AudioWord,AudioWord),SND_SetChannelVolume(AudioWord,AudioWord,AudioWord);
