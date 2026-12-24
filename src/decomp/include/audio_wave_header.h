#include "audio_resource_cleanup.h"
extern AudioWord data_020e17b4[15];
extern AudioArchive *NNS_SndArcGetCurrent(void);
extern void NNSi_SndArcWaveArcTableDisposeCallback(void *,AudioWord,void *,void *);
extern void MI_CpuCopy8(const void *,void *,AudioWord),MI_CpuFill8(void *,int,AudioWord);
